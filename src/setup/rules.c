/* Actions of the table file_rules */
#include "setup.h"

char config_file_name[] = "legend.cfg";

/* Runs the action of a rule (0: the one with this number). 0: the file is not wanted */
int16_t run_rule_action(struct file_rule *rule, int16_t rule_index)
{
    if (rule == 0) rule = &file_rules[rule_index];
    switch (rule->action) {
    case RULE_WRITE_CONFIG:
        write_config_file(install_path, config_file_name);
        break;
    case RULE_REJECT:
        return 0;
    }
    return 1;
}

/* Deletes the installed files of a rule. Not used; it was meant for a change of the video card, but nobody sets
   old_video_card */
void delete_rule_files(struct file_rule *rule)
{
    char *name_start;
    int16_t saved_video_card;
    char file_name[DOS_NAME_SIZE + 1];
    char path[MAXPATH];
    struct ffblk find_data;
    int16_t failed;

    saved_video_card = video_card;
    video_card = old_video_card;
    if (*rule->dest_pattern) expand_text_variables(rule->dest_pattern, file_name);
    else expand_text_variables(rule->source_pattern, file_name);
    sprintf(path, "%s%s\\%s", install_path, subdir_table[rule->subdir].name, file_name);
    name_start = strrchr(path, '\\') + 1;
    for (failed = findfirst(path, &find_data, FA_ARCH); failed != -1; failed = findnext(&find_data)) {
        strcpy(name_start, find_data.ff_name);
        remove(path);
    }
    video_card = saved_video_card;
}
