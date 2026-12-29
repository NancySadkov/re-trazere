/* Unpacks the archives of the distribution disks (.TZF: the format of PKZIP with the marks TWRX instead of PK34).
   The packed files are read into one large buffer, up to ARCHIVE_ENTRY_COUNT files at a time, and then written; with one
   drive the user changes the disk between the two steps. Only install_all_archives (drives.c) uses it: not in this version. */
#include "setup.h"
#include <alloc.h>
#include <fcntl.h>
#include <io.h>
#include <mem.h>

#define ARCHIVE_ENTRY_COUNT 110
#define ARCHIVE_READ_BLOCK 0x4000
#define ARCHIVE_BUFFER_RESERVE 0x4000L  /* far memory left free */
#define ARCHIVE_MARK 0x58525754L        /* TWRX */
#define EXPLODE_WORKSPACE_SIZE 12574
#define STORED_BLOCK_SIZE 0x2000
#define WRITE_BLOCK_SIZE 0x2000
#define METHOD_STORED 0
#define METHOD_IMPLODED 6
#define RULE_NOT_WANTED (-7)            /* entry_rule */
#define MATCHING (-1)
#define ARCHIVE_PATH_SIZE 40
#define EXTRA_FIELD_SIZE 256
#define RULE_NAME_SIZE 16               /* a file name or pattern of file_rules, with room for more than 8.3 */
#define SOURCE_PATTERN_SIZE 30          /* drive, dest_dir and pattern */
#define MATCH_PATTERN_SIZE 20
#define OUTPUT_PATH_SIZE 60
#define PERCENT(part, all) ((int32_t)PERCENT_ALL * (part) / (all))
#define BYTES_PER_KB 1000L              /* in install_size_kb */
#define ENTRY_CUT 1                     /* more of the file follows */

struct archive_entry {
    char name[DOS_NAME_SIZE];
    int16_t method;
    int16_t flags;
    int32_t packed_size;
    int32_t size;
    int32_t loaded_size;                /* bytes of it in the archive buffer */
};

struct zip_header {                     /* behind the mark */
    int16_t version, flags, method, time, date;
    int32_t crc, packed_size, size;
    int16_t name_length, extra_length;
};

int32_t member_bytes_left = 0;
char huge *archive_buffer = NULL;
int16_t loaded_entry_count = 0;
int16_t current_entry = 0;
char output_suspended = 0;
int32_t member_bytes_to_load = 0;
int16_t archive_disk_count = 1;

int32_t archive_resume_offset;
char progress_file_name[MAXPATH + 1];
char archive_buffer_refilled;
int32_t member_total_left;              /* packed bytes of the current file still to be read */
int32_t archive_buffer_size;
int16_t archive_handle;
char *archive_name;
char archive_end;
int16_t member_flags, member_method;
int32_t member_packed_size, member_size;
char output_path[OUTPUT_PATH_SIZE];
char far *explode_workspace;
extern struct archive_entry archive_entries[ARCHIVE_ENTRY_COUNT];              /* these three: shared.asm */
extern char huge *member_data_ptr;
extern int16_t output_handle;


int16_t pascal match_file_rule(char *member_name);
void pascal create_output_file(char *path);
void close_output_file(void);
void suspend_output_file(void);
void extract_member(void);

#define TOTAL_PERCENT() \
    PERCENT(bytes_written, BYTES_PER_KB * install_size_kb[progress_for_all_products ? product_count : product_index][video_card])

int16_t pascal open_archive(char *name)
{
    char path[ARCHIVE_PATH_SIZE];

    prompt_insert_disk(DISK_DISTRIBUTION, source_disk_number, source_drive + 'A', source_media);
    sprintf(path, "%c:\\%s", source_drive + 'A', name);
    if ((archive_handle = open(path, O_RDONLY | O_BINARY)) == -1) show_file_error(path, "Error opening file.", 1);
    archive_end = 0;
    archive_name = name;
    explode_workspace = farmalloc(EXPLODE_WORKSPACE_SIZE);
    archive_buffer_size = farcoreleft() - ARCHIVE_BUFFER_RESERVE;
    archive_buffer = farmalloc(archive_buffer_size);
    return archive_handle < 1 || archive_buffer == NULL || explode_workspace == NULL ? 1 : 0;
}

/* After the output disk was in the same drive */
int16_t pascal reopen_archive_at(char *name, int32_t offset)
{
    char path[ARCHIVE_PATH_SIZE];

    prompt_insert_disk(DISK_DISTRIBUTION, source_disk_number, source_drive + 'A', source_media);
    sprintf(path, "%c:\\%s", source_drive + 'A', name);
    if ((archive_handle = open(path, O_RDONLY | O_BINARY)) == -1) show_file_error(path, "Error opening file.", 1);
    archive_end = 0;
    archive_name = name;
    lseek(archive_handle, offset, SEEK_SET);
    return archive_handle < 1 ? 1 : 0;
}

void close_archive(void)
{
    if (archive_handle != 0) {
        close(archive_handle);
        archive_handle = 0;
    }
    if (explode_workspace != NULL) {
        farfree(explode_workspace);
        explode_workspace = NULL;
    }
    if (archive_buffer != NULL) {
        farfree((void far *)archive_buffer);
        archive_buffer = NULL;
    }
}

void pascal read_archive_string(int16_t length, char *dest)
{
    if (length != 0) {
        read(archive_handle, dest, length);
        dest[length] = 0;
    }
}

/* Original bug: a name of more than 12 letters overwrites the fields behind it */
int16_t pascal read_archive_entry_header(int16_t slot)
{
    int32_t mark;
    char extra_field[EXTRA_FIELD_SIZE];
    struct zip_header header;

    if (read(archive_handle, &mark, sizeof(mark)) != sizeof(mark) || mark != ARCHIVE_MARK) {
        archive_end = 1;
        return 0;
    }
    read(archive_handle, &header, sizeof(header));
    read_archive_string(header.name_length, archive_entries[slot].name);
    read_archive_string(header.extra_length, extra_field);
    archive_entries[slot].method = header.method;
    archive_entries[slot].packed_size = header.packed_size;
    archive_entries[slot].size = header.size;
    archive_entries[slot].flags = header.flags;
    return 1;
}

void pascal read_archive_data(int16_t handle, char huge *dest, int32_t size, char *name)
{
    int16_t count, total_percent, file_percent;
    int32_t bytes_read = 0;
    int32_t total;
    char block[ARCHIVE_READ_BLOCK];

    total = size;
    while (size != 0) {
        count = size < ARCHIVE_READ_BLOCK ? size : ARCHIVE_READ_BLOCK;
        if (read(handle, block, count) != count) show_file_error("", "Error reading .zip file", 1);
        movedata(_DS, (uint16_t)block, FP_SEG(dest), FP_OFF(dest), count);
        size -= count;
        dest += count;
        bytes_read += count;
        file_percent = PERCENT(bytes_read, total);
        total_percent = TOTAL_PERCENT();
        show_copy_progress(COPY_READING, name, file_percent, total_percent);
        poll_exit_key();
    }
}

/* Reads the next files of the archive that match a rule. Returns how many are new in the buffer (a file that did not fit
   continues as entry 0 and is not counted). Original bugs: the first memset gets the number of the places, not their size;
   the second one also clears the 29 bytes behind the table (shared.asm: member_data_ptr and output_handle, which are set
   again anyway, and bytes that nobody uses); and entry_rule has 80 places for up to 110 files: the others go into source_disk_number and the variables behind
   it (shared.asm). Of an archive with more than 110 wanted files it reads the first ones again and again: the next call starts at the
   beginning of the archive */
int16_t fill_archive_buffer(void)
{
    int32_t piece;
    int32_t buffer_left;
    char huge *load_position;
    int16_t files = 0;

    if (archive_end) {
        member_bytes_left = 0;
        member_data_ptr = NULL;
        return files;
    }
    if (archive_handle == 0) {
        suspend_output_file();
        reopen_archive_at(archive_name, archive_resume_offset);
    }
    archive_buffer_refilled = 1;
    load_position = archive_buffer;
    buffer_left = archive_buffer_size;
    if (member_bytes_to_load != 0) {
        if (loaded_entry_count > 1) {
            archive_entries[0] = archive_entries[loaded_entry_count - 1];
            entry_rule[0] = entry_rule[loaded_entry_count - 1];
            memset(&entry_rule[1], 0, ARCHIVE_ENTRY_COUNT - 1);
            memset(&archive_entries[1], 0, sizeof(archive_entries));
            current_entry = 0;
        }
        loaded_entry_count = 0;
        goto load_piece;
    }
    loaded_entry_count = 0;
    switch (dest_media) {
    case MEDIA_360K: archive_disk_count = play_disk_count_360k[product_index]; break;
    case MEDIA_720K: archive_disk_count = play_disk_count_720k[product_index]; break;
    case MEDIA_1440K: archive_disk_count = play_disk_count_1440k[product_index]; break;
    case MEDIA_1200K: archive_disk_count = play_disk_count_1200k[product_index]; break;
    default: archive_disk_count = 1;
    }
    for (current_dest_disk_number = 1; current_dest_disk_number <= archive_disk_count; current_dest_disk_number++) {
        archive_end = 0;
        lseek(archive_handle, 0L, SEEK_SET);
        while (buffer_left > 0 && loaded_entry_count < ARCHIVE_ENTRY_COUNT && read_archive_entry_header(loaded_entry_count)) {
            sprintf(progress_file_name, "%c:\\%s", source_drive + 'A', archive_entries[loaded_entry_count].name);
            if (match_file_rule(archive_entries[loaded_entry_count].name)) {
                member_bytes_to_load = archive_entries[loaded_entry_count].packed_size;
                files++;
            load_piece:
                piece = buffer_left >= member_bytes_to_load ? member_bytes_to_load : buffer_left;
                member_bytes_to_load -= piece;
                read_archive_data(archive_handle, load_position, piece, progress_file_name);
                buffer_left -= piece;
                load_position += piece;
                archive_entries[loaded_entry_count].loaded_size = piece;
                loaded_entry_count++;
            } else {
                register int16_t total_percent;

                total_percent = TOTAL_PERCENT();
                show_copy_progress(COPY_SEARCHING, progress_file_name, 0, total_percent);
                archive_entries[loaded_entry_count].name[0] = 0;
                lseek(archive_handle, archive_entries[loaded_entry_count].packed_size, SEEK_CUR);
            }
            poll_exit_key();
        }
        if (buffer_left == 0) break;
    }
    member_bytes_left = archive_entries[0].loaded_size;
    member_data_ptr = archive_buffer;
    archive_resume_offset = tell(archive_handle);
    close(archive_handle);
    archive_handle = 0;
    return files;
}

/* Copies the files of an archive that belong to the product and the destination disks, by file_rules */
void pascal unpack_archive(char *name)
{
    int16_t path_parts;
    char drive[MAXDRIVE], extension[MAXEXT], source_drive_text[MAXDRIVE];
    int16_t first_entry;
    char directory[MAXDIR];
    char file_name[RULE_NAME_SIZE];
    char source_file[MAXPATH], output_file[MAXPATH];
    char source_pattern[SOURCE_PATTERN_SIZE], dest_name[RULE_NAME_SIZE];
    struct file_rule rule;
    int16_t entry, entries;

    open_archive(name);
    if (fill_archive_buffer()) {
        for (;;) {
            archive_buffer_refilled = 0;
            do {
                entries = loaded_entry_count;
                first_entry = archive_buffer_refilled ? 1 : 0;
                archive_buffer_refilled = 0;
                for (entry = first_entry; entry < entries; entry++) {
                    member_bytes_left = archive_entries[entry].loaded_size;
                    member_flags = archive_entries[entry].flags;
                    member_method = archive_entries[entry].method;
                    member_packed_size = archive_entries[entry].packed_size;
                    member_size = archive_entries[entry].size;
                    drive[0] = directory[0] = file_name[0] = 0;
                    extension[0] = source_file[0] = output_file[0] = source_drive_text[0] = 0;
                    source_pattern[0] = dest_name[0] = 0;
                    current_entry = entry;
                    expand_text_variables(file_rules[entry_rule[entry]].source_pattern, file_name);
                    sprintf(source_pattern, "%c:%s\\%s", source_drive + 'A', dest_dir, file_name);
                    if (*file_rules[entry_rule[entry]].dest_pattern)
                        expand_text_variables(file_rules[entry_rule[entry]].dest_pattern, dest_name);
                    else expand_text_variables(file_rules[entry_rule[entry]].source_pattern, dest_name);
                    path_parts = fnsplit(source_pattern, drive, directory, file_name, extension);
                    sprintf(drive, "%c:", source_drive + 'A');
                    if (directory[0] != '\\') {
                        memmove(directory + 1, directory, strlen(directory) + 1);
                        directory[0] = '\\';
                    }
                    fnmerge(source_file, drive, directory, file_name, extension);
                    drive[0] = dest_drive + 'A';
                    if (path_parts & WILDCARDS) {
                        expand_wildcard_name(file_name, source_pattern, dest_name, archive_entries[entry].name);
                        fnsplit(source_file, source_drive_text, directory, NULL, extension);
                        fnmerge(source_file, source_drive_text, directory, archive_entries[entry].name, "");
                    } else strcpy(file_name, dest_name[0] ? dest_name : archive_entries[entry].name);
                    sprintf(directory, "%s%s", base_dir, subdir_table[file_rules[entry_rule[entry]].subdir].name);
                    if (subdir_table[file_rules[entry_rule[entry]].subdir].last_disk < current_dest_disk_number)
                        subdir_table[file_rules[entry_rule[entry]].subdir].last_disk = current_dest_disk_number;
                    fnmerge(output_file, drive, directory, file_name, "");
                    create_output_file(output_file);
                    extract_member();
                    close_output_file();
                    if (file_rules[entry_rule[entry]].action > 0 && !(!archive_end && entry + 1 >= entries)) {
                        rule = file_rules[entry_rule[entry]];
                        rule.source_pattern = source_file;
                        rule.dest_pattern = output_file;
                        run_rule_action(&rule, entry_rule[entry]);
                    }
                }
            } while (archive_buffer_refilled && loaded_entry_count > 1);
            if (archive_end) break;
            fill_archive_buffer();
        }
    }
    close_output_file();
    close_archive();
}

/* Looks for the rule of a file and notes its number in entry_rule. 0: the file is not wanted */
int16_t pascal match_file_rule(char *member_name)
{
    int16_t matched, rule_index;
    char pattern[MATCH_PATTERN_SIZE];
    char *name, *p;

    matched = 0;
    for (rule_index = 0; file_rules[rule_index].source_pattern != 0 && matched <= 0; rule_index++) {
        if (file_rules[rule_index].play_disk[dest_media] != 0 && file_rules[rule_index].product == product_index
            && (file_rules[rule_index].archive <= -1 || file_rules[rule_index].archive == current_archive_index)
            && file_rules[rule_index].play_disk[dest_media] == current_dest_disk_number) {
            expand_text_variables(file_rules[rule_index].source_pattern, pattern);
            p = pattern;
            name = member_name;
            matched = MATCHING;
            entry_rule[loaded_entry_count] = RULE_NOT_WANTED;
            while (matched == MATCHING)
                switch (*p) {
                default:
                    if (*p++ != *name++) matched = 0;
                    break;
                case '*':
                    while (*name != 0 && *name != '.') name++;
                    p++;
                    break;
                case '?':
                    p++;
                    name++;
                    break;
                case 0:
                    if ((matched = *p == *name ? 1 : 0) != 0) {
                        if (file_rules[rule_index].action < 0) {
                            matched = run_rule_action(&file_rules[rule_index], rule_index);
                            if (matched != 0) entry_rule[loaded_entry_count] = rule_index;
                        } else entry_rule[loaded_entry_count] = rule_index;
                    }
                }
        }
    }
    return matched;
}

void pascal create_output_file(char *path)
{
    char *separator;

    if (output_handle != 0) close_output_file();
    prompt_insert_disk(DISK_PLAY, file_rules[entry_rule[current_entry]].play_disk[dest_media], dest_drive + 'A', dest_media);
    if (file_rules[entry_rule[current_entry]].action == RULE_APPEND) output_handle = open(path, O_RDWR | O_APPEND | O_BINARY);
    else output_handle = _creat(path, FA_ARCH);
    if (output_handle == -1) {
        separator = strrchr(path, '\\');
        if (separator != 0 && separator[-1] != ':') {
            *separator = 0;
            if (make_directory_path(path, 1)) {
                *separator = '\\';
                if ((output_handle = _creat(path, FA_ARCH)) == -1) show_file_error(path, "Unable to create output file.", 1);
            } else show_file_error(path, "Unable to create output file's directory.", 1);
        } else show_file_error(path, "Unable to create output file/directory.", 1);
    }
    output_suspended = 0;
    strcpy(output_path, path);
}

void suspend_output_file(void)
{
    output_suspended = 1;
    close(output_handle);
    output_handle = 0;
}

void close_output_file(void)
{
    if (output_handle != 0) {
        close(output_handle);
        output_handle = 0;
    }
}

/* Called by explode for every unpacked block */
void far pascal explode_write_callback(char far *buffer, uint16_t far *size)
{
    int32_t file_length = 0;
    int16_t file_percent;
    char block[WRITE_BLOCK_SIZE];

    if (output_suspended) {
        prompt_insert_disk(DISK_PLAY, file_rules[entry_rule[current_entry]].play_disk[dest_media], dest_drive + 'A', dest_media);
        if (output_path[0] != ' ') {
            if ((output_handle = open(output_path, O_RDWR | O_CREAT | O_BINARY)) == -1)
                show_file_error(output_path, "Unable to reopen output file.", 1);
            lseek(output_handle, 0L, SEEK_END);
            output_suspended = 0;
        }
    }
    if (*size != 0) {
        register int16_t total_percent;

        movedata(FP_SEG(buffer), FP_OFF(buffer), _DS, (uint16_t)block, *size);
        if (write(output_handle, block, *size) != *size) show_file_error(output_path, "Error writing output file.", 1);
        file_length = filelength(output_handle);
        bytes_written += *size;
        file_percent = PERCENT(file_length, archive_entries[current_entry].size);
        total_percent = TOTAL_PERCENT();
        show_copy_progress(COPY_WRITING, output_path, file_percent, total_percent);
    }
}

/* Called by explode for more packed bytes */
uint16_t far pascal explode_read_callback(char far *buffer, uint16_t far *size)
{
    uint16_t count;

    if (member_total_left == 0) return 0;
    count = *size < member_bytes_left ? *size : member_bytes_left;
    movedata(FP_SEG(member_data_ptr), FP_OFF(member_data_ptr), FP_SEG(buffer), FP_OFF(buffer), count);
    member_total_left -= count;
    member_bytes_left -= count;
    member_data_ptr += count;
    if (member_bytes_left == 0 && member_total_left > 0) fill_archive_buffer();
    return count;
}

void copy_stored_member(void)
{
    uint16_t bytes_read, block_size = STORED_BLOCK_SIZE;
    uint16_t far *read_count = &bytes_read, far *read_size = &block_size;

    while ((bytes_read = explode_read_callback(explode_workspace, read_size)) > 0)
        explode_write_callback(explode_workspace, read_count);
}

void extract_member(void)
{
    member_total_left = member_packed_size;
    switch (member_method) {
    case METHOD_STORED:
        copy_stored_member();
        break;
    case METHOD_IMPLODED:
        if (explode(explode_read_callback, explode_write_callback, explode_workspace) != 0)
            show_file_error(output_path, "Error decompressing file.", 1);
    }
}
