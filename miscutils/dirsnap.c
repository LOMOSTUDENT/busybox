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
//usage:    "-s|-d FILE DIR"
//usage:#define dirsnap_full_usage "\n\n"
//usage:    "Save or compare snapshot of DIR\n"
//usage:    "\n	-s	Save snapshot to FILE"
//usage:    "\n	-d	Compare DIR with snapshot in FILE"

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

struct ent {
	char *path;
	long long size;
	long long mtime;
	int seen;
};
/* ponytail: globals; BusyBox-style G struct if it grows */
static struct ent *ents;
static unsigned n_ents;

static void snapshot_load(const char *snapfile)
{
	FILE *fp = xfopen_for_read(snapfile);
	char *line;

	while ((line = xmalloc_fgetline(fp)) != NULL) {
		char *tab1 = strchr(line, '\t');
		char *tab2 = tab1 ? strchr(tab1 + 1, '\t') : NULL;

		if (!tab2) {
			free(line);
			continue;
		}
		*tab1 = '\0';
		ents = xrealloc_vector(ents, 4, n_ents);
		ents[n_ents].path = line;
		ents[n_ents].size = atoll(tab1 + 1);
		ents[n_ents].mtime = atoll(tab2 + 1);
		ents[n_ents].seen = 0;
		n_ents++;
	}
	fclose(fp);
}

static int FAST_FUNC diff_file(struct recursive_state *state UNUSED_PARAM,
		const char *path, struct stat *st)
{
	unsigned i;

	/* ponytail: linear search O(n^2); sort + bsearch if thousands of files */
	for (i = 0; i < n_ents; i++) {
		if (strcmp(ents[i].path, path) == 0) {
			ents[i].seen = 1;
			if (ents[i].size != (long long)st->st_size
			 || ents[i].mtime != (long long)st->st_mtime
			) {
				printf("~ %s\n", path);
			}
			return TRUE;
		}
	}
	printf("+ %s\n", path);
	return TRUE;
}

static void snapshot_diff(const char *snapfile, const char *dir)
{
	unsigned i;

	snapshot_load(snapfile);
	recursive_action(dir, ACTION_RECURSE, diff_file, NULL, NULL);
	for (i = 0; i < n_ents; i++)
		if (!ents[i].seen)
			printf("- %s\n", ents[i].path);
}

int dirsnap_main(int argc, char **argv) MAIN_EXTERNALLY_VISIBLE;
int dirsnap_main(int argc UNUSED_PARAM, char **argv)
{
    if (argv[1]&&strcmp(argv[1], "-s") ==0 &&argv[2]&&argv[3]){
        snapshot_save(argv[2],argv[3]);
        return EXIT_SUCCESS;
    }
    if (argv[1] && strcmp(argv[1], "-d") == 0 && argv[2] && argv[3]) {
        snapshot_diff(argv[2], argv[3]);
        return EXIT_SUCCESS;
    }
    bb_show_usage();
}