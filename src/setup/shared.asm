; Variables whose order matters. Original bug: fill_archive_buffer (archive.c) takes up to 110 files, but entry_rule has only 80 places.
; From the 81st file on it overwrites what lies behind it, first source_disk_number. The second one: a memset of that function
; clears one entry (29 bytes) behind archive_entries. The compiler would sort the variables in another way.

DGROUP  GROUP _BSS
_BSS    SEGMENT WORD PUBLIC 'BSS'
        PUBLIC _entry_rule, _source_disk_number, _video_id_result, _route_fingerprint, _vga_rom_checksum, _bios_rom_checksum
        PUBLIC _text_buffer, _message_buffer, _archive_entries, _member_data_ptr, _output_handle

ENTRY_RULE_COUNT EQU 80                 ; as in tables.h
TEXT_BUFFER_SIZE EQU 1000               ; setup.h
MESSAGE_BUFFER_SIZE EQU 500
CHECKSUMS       EQU 3                   ; samples
ARCHIVE_ENTRY_COUNT EQU 110             ; archive.c
ARCHIVE_ENTRY_SIZE EQU 29               ; struct archive_entry
UNUSED_SIZE     EQU 30

_entry_rule         DW ENTRY_RULE_COUNT DUP (?)         ; row of file_rules for each file in the archive buffer
_source_disk_number DW ?                                ; distribution disk that is read
_video_id_result    DW 2 DUP (?)                        ; struct video_id
_route_fingerprint  DW ?                                ; check number for ROUTE=
_vga_rom_checksum   DW CHECKSUMS DUP (?)
_bios_rom_checksum  DW CHECKSUMS DUP (?)
_text_buffer        DB TEXT_BUFFER_SIZE DUP (?)
_message_buffer     DB MESSAGE_BUFFER_SIZE DUP (?)
_archive_entries    DB ARCHIVE_ENTRY_COUNT * ARCHIVE_ENTRY_SIZE DUP (?)
_member_data_ptr    DD ?                                ; next packed byte in archive_buffer
_output_handle      DW ?                                ; 0: no file is open
                    DB UNUSED_SIZE DUP (?)              ; also in the original
_BSS    ENDS
        END
