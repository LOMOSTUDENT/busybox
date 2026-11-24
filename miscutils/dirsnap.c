/* vi: set sw=4 ts=4: */
/*
 * dirsnap - save a directory snapshot and compare it later
 * Licensed under GPLv2, see file LICENSE in this source tree.
 */
//config:config DIRSNAP
//config:   bool "dirsnap (save and compare directory snapshots)"
//config:   default y
//config:   help
//config:   save directory state to a file and compare it later. 

//applet:IF_DIRSNAP(APPLET(dirsnap, BB_DIR_USR_BIN, BB_SUID_DROP))

//kbuild:lib-$(CONFIG_DIRSNAP) += dirsnap.o

//usage:#define dirsnap_trivial_usage
//usage:    "-s FILE DIR"
//usage:#define dirsnap_full_usage "\n\n"
//usage:    "Save snapshot of DIR to FILE"

#include "libbb.h"

/*파일 하나당 "경로\t크기\t수정시간" 한 줄 */
static int FAST_FUNC snap_file(struct recursive_state *state,
        const char *path, struct stat *st)
{
    fprintf((FILE *)state->userData, "%s\t%lld\t%lld\n",
        path, (long long)st->st_size, (long long)st->st_mtime);
    return TRUE;
}

static void snapshot_save(const char *snapfile, const char *dir)
{
    FILE *fp = xfopen_for_write(snapfile);
    recursive_action(dir, ACTION_RECURSE, snap_file, NULL,fp);
    fclose(fp);
}

int dirsnap_main(int argc, char **argv) MAIN_EXTERNALLY_VISIBLE;
int dirsnap_main(int argc UNUSED_PARAM, char **argv)
{
    if (argv[1]&&strcmp(argv[1], "-s") ==0 &&argv[2]&&argv[3]){
        snapshot_save(argv[2],argv[3]);
        return EXIT_SUCCESS;
    }
    bb_show_usage();
}