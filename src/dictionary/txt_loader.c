#include "txt_loader.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static char *trim_whitespace(char *str) {
    char *end;
    if (!str) return NULL;

    while (*str && isspace((unsigned char)*str)) {
        str++;
    }
    if (*str == '\0') return str;

    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) {
        *end = '\0';
        end--;
    }
    return str;
}

static WordType parse_word_type(const char *type_str) {
    if (type_str && strcmp(type_str, "EASTER_EGG_KWITANG") == 0) {
        return WORD_EASTER_EGG_KWITANG;
    }
    return WORD_NORMAL;
}

int load_kamus_txt(const char *filepath, RBHashMap *en_to_id, RBHashMap *id_to_en) {
    FILE *fp;
    char line[512];
    int loaded_count = 0;

    if (!filepath || !en_to_id || !id_to_en) return -1;

    fp = fopen(filepath, "r");
    if (!fp) return -1;

    while (fgets(line, sizeof(line), fp) != NULL) {
        char *p1;
        char *p2;
        char *en;
        char *id;
        char *type_str;
        WordType tipe;

        /* Hilangkan newline \r atau \n */
        line[strcspn(line, "\r\n")] = '\0';

        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        p1 = strchr(line, '|');
        if (!p1) continue;
        *p1 = '\0';

        p2 = strchr(p1 + 1, '|');
        if (!p2) continue;
        *p2 = '\0';

        en = trim_whitespace(line);
        id = trim_whitespace(p1 + 1);
        type_str = trim_whitespace(p2 + 1);

        if (en[0] == '\0' || id[0] == '\0') {
            continue;
        }

        tipe = parse_word_type(type_str);

        rb_insert(en_to_id, en, id, tipe);
        rb_insert(id_to_en, id, en, tipe);
        loaded_count++;
    }

    fclose(fp);
    return loaded_count;
}
