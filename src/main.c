#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include "dictionary/txt_loader.h"
#include "easteregg/gimmick.h"
#include "structures/queue.h"
#include "structures/rb_hashmap.h"
#include "structures/sorting.h"
#include "structures/stack.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define WINDOW_WIDTH 1120
#define WINDOW_HEIGHT 740
#define MAX_WORDS 1024
#define RECENT_QUEUE_CAP 8

#define MODE_EN_TO_ID 0
#define MODE_ID_TO_EN 1

typedef struct {
    RBHashMap dictEnToId;
    RBHashMap dictIdToEn;
    HistoryStack historyStack;
    RecentQueue recentQueue;

    int currentMode;
    SortMode sortMode;

    const RBNode *wordList[MAX_WORDS];
    int wordListCount;

    char searchInput[128];
    char lastFilterText[128];
    bool searchEditMode;

    Vector2 listScroll;

    int hasResult;
    int resultFound;
    char currentWord[RB_KEY_MAX];
    char currentArti[RB_ARTI_MAX];
    WordType currentType;
    int easterEggTriggered;
    char statusMessage[256];
    int loadedEntries;
} AppState;

static const RBHashMap *active_map(const AppState *app) {
    return (app->currentMode == MODE_EN_TO_ID) ? &app->dictEnToId : &app->dictIdToEn;
}

static void refresh_word_list(AppState *app) {
    const RBHashMap *map = active_map(app);
    app->wordListCount = rb_inorder_filter(map, app->searchInput, app->wordList, MAX_WORDS);
    if (app->sortMode != SORT_AZ_INORDER) {
        merge_sort_nodes(app->wordList, app->wordListCount, app->sortMode);
    }
    snprintf(app->lastFilterText, sizeof(app->lastFilterText), "%s", app->searchInput);
}

static void trim_copy(char *dst, size_t dst_size, const char *src) {
    size_t len;
    const char *start = src;
    if (!dst || dst_size == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }
    snprintf(dst, dst_size, "%s", start);
    len = strlen(dst);
    while (len > 0 && isspace((unsigned char)dst[len - 1])) {
        dst[len - 1] = '\0';
        len--;
    }
}

static void perform_lookup(AppState *app, const char *raw_word, int target_mode, int push_prev_to_stack) {
    char query[RB_KEY_MAX];
    const RBHashMap *map;
    RBNode *found;

    trim_copy(query, sizeof(query), raw_word);
    if (query[0] == '\0') {
        snprintf(app->statusMessage, sizeof(app->statusMessage),
                 "Masukkan kata yang ingin dicari terlebih dahulu.");
        return;
    }

    if (push_prev_to_stack && app->hasResult && app->resultFound) {
        if (!(app->currentMode == target_mode &&
              rb_strcasecmp(app->currentWord, query) == 0)) {
            stack_push(&app->historyStack, app->currentWord, app->currentMode);
        }
    }

    if (app->currentMode != target_mode) {
        app->currentMode = target_mode;
        app->listScroll = (Vector2){0, 0};
        refresh_word_list(app);
    }

    map = active_map(app);
    found = rb_search(map, query);

    app->hasResult = 1;
    if (found != NULL) {
        app->resultFound = 1;
        snprintf(app->currentWord, sizeof(app->currentWord), "%s", found->key);
        snprintf(app->currentArti, sizeof(app->currentArti), "%s", found->arti);
        app->currentType = found->tipe;

        queue_enqueue(&app->recentQueue, found->key, found->arti, app->currentMode);

        if (is_kwitang_easter_egg(found->key, app->currentMode, found->tipe)) {
            int player = trigger_kwitang_gimmick(KWITANG_VIDEO_PATH);
            app->easterEggTriggered = 1;
            if (player == 1) {
                snprintf(app->statusMessage, sizeof(app->statusMessage),
                         "EASTER EGG KWITANG! Memutar %s via ffplay (pop-up 360x640).",
                         KWITANG_VIDEO_PATH);
            } else if (player == 2) {
                snprintf(app->statusMessage, sizeof(app->statusMessage),
                         "EASTER EGG KWITANG! Memutar %s via xdg-open.",
                         KWITANG_VIDEO_PATH);
            } else {
                snprintf(app->statusMessage, sizeof(app->statusMessage),
                         "EASTER EGG KWITANG terpicu, tetapi %s tidak ditemukan.",
                         KWITANG_VIDEO_PATH);
            }
        } else {
            app->easterEggTriggered = 0;
            snprintf(app->statusMessage, sizeof(app->statusMessage),
                     "Kata ditemukan via Red-Black Tree Hashmap.");
        }
    } else {
        app->resultFound = 0;
        snprintf(app->currentWord, sizeof(app->currentWord), "%s", query);
        app->currentArti[0] = '\0';
        app->currentType = WORD_NORMAL;
        app->easterEggTriggered = 0;
        snprintf(app->statusMessage, sizeof(app->statusMessage),
                 "Kata \"%s\" tidak ditemukan pada mode %s.",
                 query,
                 (app->currentMode == MODE_EN_TO_ID) ? "EN -> ID" : "ID -> EN");
    }
}

static void handle_back_action(AppState *app) {
    char prev_word[STACK_WORD_MAX];
    int prev_mode = MODE_EN_TO_ID;
    if (stack_pop(&app->historyStack, prev_word, sizeof(prev_word), &prev_mode)) {
        perform_lookup(app, prev_word, prev_mode, 0);
    }
}

static void toggle_language_mode(AppState *app) {
    app->currentMode = (app->currentMode == MODE_EN_TO_ID) ? MODE_ID_TO_EN : MODE_EN_TO_ID;
    app->listScroll = (Vector2){0, 0};
    refresh_word_list(app);
    snprintf(app->statusMessage, sizeof(app->statusMessage),
             "Mode kamus diubah ke %s.",
             (app->currentMode == MODE_EN_TO_ID) ? "English -> Indonesia" : "Indonesia -> English");
}

static void cycle_sort_mode(AppState *app) {
    app->sortMode = (SortMode)(((int)app->sortMode + 1) % 4);
    app->listScroll = (Vector2){0, 0};
    refresh_word_list(app);
    snprintf(app->statusMessage, sizeof(app->statusMessage),
             "Urutan diubah ke %s (%d kata).",
             sort_mode_label(app->sortMode), app->wordListCount);
}

static void draw_header(AppState *app) {
    Rectangle headerRect = {0, 0, WINDOW_WIDTH, 70};
    Rectangle modeBtnRect = {690, 16, 175, 38};
    Rectangle backBtnRect = {880, 16, 215, 38};
    char backText[64];

    DrawRectangleRec(headerRect, (Color){24, 34, 56, 255});
    DrawText("KAMUS BILINGUAL C (PURE C + RAYLIB)", 24, 14, 22, RAYWHITE);
    DrawText("RB-Tree Hashmap | BST In-Order | Stack | Doubly-LL Queue | Merge Sort",
             24, 42, 13, (Color){176, 196, 222, 255});

    if (GuiButton(modeBtnRect, (app->currentMode == MODE_EN_TO_ID)
                                   ? "Mode: EN -> ID"
                                   : "Mode: ID -> EN")) {
        toggle_language_mode(app);
    }

    snprintf(backText, sizeof(backText), "< Back (Stack: %d)", app->historyStack.size);
    if (stack_is_empty(&app->historyStack)) {
        GuiSetState(STATE_DISABLED);
        GuiButton(backBtnRect, backText);
        GuiSetState(STATE_NORMAL);
    } else {
        if (GuiButton(backBtnRect, backText)) {
            handle_back_action(app);
        }
    }
}

static void draw_search_bar(AppState *app) {
    Rectangle searchBoxRect = {24, 86, 760, 40};
    Rectangle searchBtnRect = {796, 86, 145, 40};
    Rectangle clearBtnRect = {953, 86, 142, 40};
    bool wasEditing = app->searchEditMode;
    bool triggerSearch = false;

    if (GuiTextBox(searchBoxRect, app->searchInput, sizeof(app->searchInput), app->searchEditMode)) {
        app->searchEditMode = !app->searchEditMode;
        if (wasEditing && IsKeyPressed(KEY_ENTER)) {
            triggerSearch = true;
        }
    }

    if (app->searchInput[0] == '\0' && !app->searchEditMode) {
        DrawText("Ketik kata untuk dicari / difilter (contoh: apple, book, buku)...",
                 (int)searchBoxRect.x + 12, (int)searchBoxRect.y + 12, 15, GRAY);
    }

    if (strcmp(app->searchInput, app->lastFilterText) != 0) {
        app->listScroll = (Vector2){0, 0};
        refresh_word_list(app);
    }

    if (GuiButton(searchBtnRect, "Cari Kata") || triggerSearch) {
        perform_lookup(app, app->searchInput, app->currentMode, 1);
    }

    if (GuiButton(clearBtnRect, "Reset Filter")) {
        app->searchInput[0] = '\0';
        app->searchEditMode = false;
        app->listScroll = (Vector2){0, 0};
        refresh_word_list(app);
        snprintf(app->statusMessage, sizeof(app->statusMessage),
                 "Filter direset. Menampilkan semua %d kosakata (%s).",
                 app->wordListCount, sort_mode_label(app->sortMode));
    }
}

static void draw_sidebar_vocab_list(AppState *app) {
    Rectangle panelBg = {24, 142, 360, 574};
    Rectangle sortBtnRect = {36, 154, 336, 36};
    Rectangle scrollBounds = {36, 224, 336, 480};
    Rectangle contentRect;
    Rectangle viewRect = {0};
    char countLabel[96];
    char sortLabel[96];
    float rowHeight = 34.0f;
    Vector2 mousePos = GetMousePosition();
    int i;

    DrawRectangleRounded(panelBg, 0.02f, 8, WHITE);
    DrawRectangleLinesEx(panelBg, 1.5f, (Color){203, 213, 225, 255});

    snprintf(sortLabel, sizeof(sortLabel), "Urutkan: %s", sort_mode_label(app->sortMode));
    if (GuiButton(sortBtnRect, sortLabel)) {
        cycle_sort_mode(app);
    }

    if (app->searchInput[0] != '\0') {
        snprintf(countLabel, sizeof(countLabel), "Daftar Kosakata (%d kata - terfilter)", app->wordListCount);
    } else {
        snprintf(countLabel, sizeof(countLabel), "Daftar Kosakata (%d kata)", app->wordListCount);
    }
    DrawText(countLabel, 38, 200, 15, (Color){30, 41, 59, 255});

    contentRect = (Rectangle){
        0, 0,
        scrollBounds.width - 16,
        (app->wordListCount > 0) ? (app->wordListCount * rowHeight) : rowHeight
    };

    GuiScrollPanel(scrollBounds, NULL, contentRect, &app->listScroll, &viewRect);

    BeginScissorMode((int)viewRect.x, (int)viewRect.y, (int)viewRect.width, (int)viewRect.height);
    if (app->wordListCount == 0) {
        DrawText("Tidak ada kata yang cocok.",
                 (int)viewRect.x + 12, (int)viewRect.y + 14, 15, GRAY);
    } else {
        for (i = 0; i < app->wordListCount; i++) {
            const RBNode *node = app->wordList[i];
            Rectangle rowRect = {
                viewRect.x + 4,
                viewRect.y + app->listScroll.y + (i * rowHeight) + 2,
                viewRect.width - 8,
                rowHeight - 4
            };
            bool isSelected;
            bool isHovered;
            Color bgColor;
            char displayText[160];
            char lenBadge[32];
            int lenWidth;

            if (rowRect.y + rowRect.height < viewRect.y ||
                rowRect.y > viewRect.y + viewRect.height) {
                continue;
            }

            isSelected = (app->hasResult && app->resultFound &&
                          rb_strcasecmp(app->currentWord, node->key) == 0);
            isHovered = CheckCollisionPointRec(mousePos, viewRect) &&
                        CheckCollisionPointRec(mousePos, rowRect);

            if (isSelected) {
                bgColor = (Color){219, 234, 254, 255};
            } else if (isHovered) {
                bgColor = (Color){241, 245, 249, 255};
            } else {
                bgColor = (i % 2 == 0) ? WHITE : (Color){248, 250, 252, 255};
            }

            DrawRectangleRounded(rowRect, 0.15f, 4, bgColor);

            snprintf(lenBadge, sizeof(lenBadge), "(%lu)", (unsigned long)strlen(node->key));
            lenWidth = MeasureText(lenBadge, 13);
            DrawText(lenBadge,
                     (int)(rowRect.x + rowRect.width - lenWidth - 10),
                     (int)rowRect.y + 8, 13, (Color){100, 116, 139, 255});

            if (node->tipe == WORD_EASTER_EGG_KWITANG) {
                snprintf(displayText, sizeof(displayText), "%d. %s [KWITANG]", i + 1, node->key);
                DrawText(displayText, (int)rowRect.x + 10, (int)rowRect.y + 7, 15,
                         (Color){190, 24, 93, 255});
            } else {
                snprintf(displayText, sizeof(displayText), "%d. %s", i + 1, node->key);
                DrawText(displayText, (int)rowRect.x + 10, (int)rowRect.y + 7, 15,
                         (Color){30, 41, 59, 255});
            }

            if (isHovered && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
                perform_lookup(app, node->key, app->currentMode, 1);
            }
        }
    }
    EndScissorMode();
}

static void draw_result_card(AppState *app) {
    Rectangle cardRect = {402, 142, 693, 290};
    Rectangle badgeRect = {424, 162, 180, 28};
    char statsLine[192];

    DrawRectangleRounded(cardRect, 0.02f, 8, WHITE);
    DrawRectangleLinesEx(cardRect, 1.5f, (Color){203, 213, 225, 255});

    DrawRectangleRounded(badgeRect, 0.3f, 6,
                         (app->currentMode == MODE_EN_TO_ID)
                             ? (Color){37, 99, 235, 255}
                             : (Color){5, 150, 105, 255});
    DrawText((app->currentMode == MODE_EN_TO_ID) ? "ENGLISH -> INDONESIA" : "INDONESIA -> ENGLISH",
             (int)badgeRect.x + 12, (int)badgeRect.y + 7, 13, RAYWHITE);

    if (!app->hasResult) {
        DrawText("Selamat Datang di Kamus Struktur Data!", 424, 214, 24, (Color){15, 23, 42, 255});
        DrawText("Pilih kata di daftar sebelah kiri atau ketik kata di kolom pencarian.",
                 424, 252, 16, (Color){71, 85, 105, 255});
        DrawText("Petunjuk: Coba cari kata \"book\" (EN->ID) atau \"buku\" (ID->EN)!",
                 424, 282, 16, (Color){190, 24, 93, 255});
    } else if (app->resultFound) {
        DrawText(app->currentWord, 424, 206, 34, (Color){15, 23, 42, 255});
        DrawLine(424, 252, 1070, 252, (Color){226, 232, 240, 255});
        DrawText("Terjemahan:", 424, 266, 15, (Color){100, 116, 139, 255});
        DrawText(app->currentArti, 424, 290, 28, (Color){30, 64, 175, 255});

        if (app->easterEggTriggered) {
            Rectangle eeRect = {424, 336, 645, 34};
            DrawRectangleRounded(eeRect, 0.2f, 6, (Color){253, 242, 248, 255});
            DrawRectangleLinesEx(eeRect, 1.0f, (Color){244, 114, 182, 255});
            DrawText("EASTER EGG KWITANG AKTIF! Video assets/kwitang.mp4 dijalankan.",
                     436, 345, 15, (Color){190, 24, 93, 255});
        }
    } else {
        DrawText("Kata Tidak Ditemukan", 424, 212, 28, (Color){185, 28, 28, 255});
        DrawText(app->statusMessage, 424, 254, 16, (Color){71, 85, 105, 255});
    }

    snprintf(statsLine, sizeof(statsLine),
             "RB-Tree EN->ID: %d | RB-Tree ID->EN: %d | History Stack: %d | Recent Queue: %d/%d",
             app->dictEnToId.size, app->dictIdToEn.size,
             app->historyStack.size, app->recentQueue.size, app->recentQueue.capacity);
    DrawText(statsLine, 424, 386, 13, (Color){100, 116, 139, 255});
    DrawText(app->statusMessage, 424, 406, 13, (Color){51, 65, 85, 255});
}

static void draw_recent_searches_panel(AppState *app) {
    Rectangle panelRect = {402, 448, 693, 268};
    Rectangle clearQueueBtn = {960, 460, 118, 30};
    const QueueNode *recentNodes[RECENT_QUEUE_CAP];
    int recentCount;
    int i;
    Vector2 mousePos = GetMousePosition();

    DrawRectangleRounded(panelRect, 0.02f, 8, WHITE);
    DrawRectangleLinesEx(panelRect, 1.5f, (Color){203, 213, 225, 255});

    DrawText("Pencarian Terakhir (Queue - Doubly Linked-List)",
             424, 466, 17, (Color){15, 23, 42, 255});

    if (queue_is_empty(&app->recentQueue)) {
        GuiSetState(STATE_DISABLED);
        GuiButton(clearQueueBtn, "Hapus Riwayat");
        GuiSetState(STATE_NORMAL);
    } else {
        if (GuiButton(clearQueueBtn, "Hapus Riwayat")) {
            queue_clear(&app->recentQueue);
        }
    }

    recentCount = queue_to_array_recent_first(&app->recentQueue, recentNodes, RECENT_QUEUE_CAP);
    if (recentCount == 0) {
        DrawText("Belum ada riwayat pencarian.", 424, 514, 15, GRAY);
        return;
    }

    for (i = 0; i < recentCount; i++) {
        const QueueNode *qnode = recentNodes[i];
        int col = i % 2;
        int row = i / 2;
        Rectangle itemRect = {
            424.0f + col * 332.0f,
            504.0f + row * 48.0f,
            318.0f,
            40.0f
        };
        bool hovered = CheckCollisionPointRec(mousePos, itemRect);
        char line[512];

        DrawRectangleRounded(itemRect, 0.15f, 4,
                             hovered ? (Color){224, 242, 254, 255} : (Color){248, 250, 252, 255});
        DrawRectangleLinesEx(itemRect, 1.0f, (Color){226, 232, 240, 255});

        snprintf(line, sizeof(line), "[%s] %s -> %s",
                 (qnode->mode == MODE_EN_TO_ID) ? "EN" : "ID",
                 qnode->word, qnode->arti);
        if (strlen(line) > 38) {
            line[35] = '.';
            line[36] = '.';
            line[37] = '.';
            line[38] = '\0';
        }
        DrawText(line, (int)itemRect.x + 10, (int)itemRect.y + 12, 14,
                 (Color){30, 41, 59, 255});

        if (hovered && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            perform_lookup(app, qnode->word, qnode->mode, 1);
        }
    }
}

int main(void) {
    AppState app;
    memset(&app, 0, sizeof(app));

    rb_init(&app.dictEnToId);
    rb_init(&app.dictIdToEn);
    stack_init(&app.historyStack);
    queue_init(&app.recentQueue, RECENT_QUEUE_CAP);

    app.currentMode = MODE_EN_TO_ID;
    app.sortMode = SORT_AZ_INORDER;

    app.loadedEntries = load_kamus_txt("assets/kamus.txt", &app.dictEnToId, &app.dictIdToEn);
    if (app.loadedEntries < 0) {
        snprintf(app.statusMessage, sizeof(app.statusMessage),
                 "Gagal membuka assets/kamus.txt! Jalankan dari root folder proyek.");
    } else {
        snprintf(app.statusMessage, sizeof(app.statusMessage),
                 "Berhasil memuat %d entri dari assets/kamus.txt.", app.loadedEntries);
    }

    refresh_word_list(&app);

    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Kamus English-Indonesia | Pure C + Raylib");
    SetTargetFPS(60);
    GuiSetStyle(DEFAULT, TEXT_SIZE, 15);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground((Color){241, 245, 249, 255});

        draw_header(&app);
        draw_search_bar(&app);
        draw_sidebar_vocab_list(&app);
        draw_result_card(&app);
        draw_recent_searches_panel(&app);

        EndDrawing();
    }

    CloseWindow();

    queue_clear(&app.recentQueue);
    stack_clear(&app.historyStack);
    rb_destroy(&app.dictEnToId);
    rb_destroy(&app.dictIdToEn);

    return 0;
}
