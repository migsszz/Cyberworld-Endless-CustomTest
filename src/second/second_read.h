/* What the second screen's panels show (second_read.c), read once a frame
 * after the game's into S2: the folder and the pack, the battle, the
 * NaviCustomizer, the PET's home, MegaMan's status, the Library, E-Mail, a
 * shop, a trader. */
#ifndef CW_SECOND_READ_H
#define CW_SECOND_READ_H

#include <stdbool.h>
#include <stdint.h>

/* The pack's chips (a folder's entries, chip_entry.h) and the copies of
 * each beside the folder's own, up to `most`; `apart`, where BN6's counts
 * leave the folder's out by themselves: its editor's and its trade screen's */
int second_pack_now(uint16_t *entry, uint8_t *count, int most, bool apart);
/* The folder and its limits, and nothing of the pack */
void second_read_makeup(void);
void second_read_folder(void);
/* (... of the pack its lines from `first` on, `n` at most: the page the panel shows, or the two a finger slides between) */
void second_read_pack(int first, int n);
/* (`coming`: BN6's chip window is on its way to this display and none of it shows yet) */
void second_read_battle(bool coming);
void second_read_navicust(void);
void second_read_home(void);
void second_read_status(void);
/* (whether the run's Library is up over the PET's menu, src/library/: its panel then) */
bool second_library_up(void);
void second_read_library(void);
void second_read_mail(void);
void second_read_shop(void);
void second_read_trader(void);

#endif
