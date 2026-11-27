#include "gimmick.h"

#include <stdio.h>
#include <stdlib.h>

static int file_exists(const char *path) {
    FILE *fp;
    if (!path) return 0;
    fp = fopen(path, "rb");
    if (!fp) return 0;
    fclose(fp);
    return 1;
}

static int command_exists(const char *cmd) {
    char check_cmd[128];
    int rc;
    if (!cmd) return 0;
    snprintf(check_cmd, sizeof(check_cmd), "command -v %s >/dev/null 2>&1", cmd);
    rc = system(check_cmd);
    return (rc == 0);
}

int is_kwitang_easter_egg(const char *word, int mode, WordType tipe) {
    if (tipe == WORD_EASTER_EGG_KWITANG) return 1;
    if (!word) return 0;
    if (mode == 0 && rb_strcasecmp(word, "book") == 0) return 1;
    if (mode == 1 && rb_strcasecmp(word, "buku") == 0) return 1;
    return 0;
}

int trigger_kwitang_gimmick(const char *video_path) {
    const char *target = (video_path && video_path[0] != '\0')
                             ? video_path
                             : KWITANG_VIDEO_PATH;
    char cmd[512];

    if (!file_exists(target)) {
        return 0;
    }

    if (command_exists("ffplay")) {
        snprintf(cmd, sizeof(cmd),
                 "ffplay -noborder -autoexit -x 360 -y 640 \"%s\" >/dev/null 2>&1 &",
                 target);
        if (system(cmd) != -1) {
            return 1;
        }
    }

    snprintf(cmd, sizeof(cmd),
             "xdg-open \"%s\" >/dev/null 2>&1 &",
             target);
    if (system(cmd) != -1) {
        return 2;
    }

    return 0;
}
