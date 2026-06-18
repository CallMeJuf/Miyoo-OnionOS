#ifndef GAME_SWITCHER_FAVORITES_H__
#define GAME_SWITCHER_FAVORITES_H__

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "cjson/cJSON.h"
#include "utils/file.h"
#include "utils/json.h"

#include "gs_model.h"

#define FAVORITES_PATH "/mnt/SDCARD/Roms/favourite.json"
#define FAVORITES_LINE_MAX (STR_MAX * 6)

/**
 * @brief Search the favorites list for an entry matching the given rom path.
 *
 * @param rompath Absolute path of the rom file.
 * @return The 1-based line number of the matching entry, or 0 if not found.
 */
static int favorites_findLineNo(const char *rompath)
{
    FILE *fp = fopen(FAVORITES_PATH, "r");
    if (fp == NULL)
        return 0;

    char line[FAVORITES_LINE_MAX];
    int lineNo = 0;
    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        lineNo++;
        char rp[STR_MAX * 2] = "";
        cJSON *json = cJSON_Parse(line);
        if (json == NULL)
            continue;
        json_getString(json, "rompath", rp);
        cJSON_Delete(json);
        if (strcmp(rp, rompath) == 0) {
            found = lineNo;
            break;
        }
    }

    fclose(fp);
    return found;
}

/**
 * @brief Toggle whether a game is in the favorites list.
 *
 * If the game is already a favorite it is removed; otherwise it is appended.
 *
 * @param game Pointer to the game entry to toggle.
 * @return true  if the game was added to favorites.
 * @return false if the game was removed from favorites.
 */
bool favorites_toggle(Game_s *game)
{
    int lineNo = favorites_findLineNo(game->recentItem.rompath);
    if (lineNo > 0) {
        file_delete_line(FAVORITES_PATH, lineNo);
        return false;
    }

    /* Build the JSON entry in the same format as the rest of the favorites
     * file (and consistent with JsonGameEntry_toJson in JsonGameEntry.h). */
    char entry[FAVORITES_LINE_MAX];
    int written = snprintf(entry, sizeof(entry),
        "{\"label\":\"%s\",\"launch\":\"%s\",\"type\":%d",
        game->recentItem.label,
        game->recentItem.launch,
        game->recentItem.type);

    if (strlen(game->recentItem.imgpath) > 0) {
        written += snprintf(entry + written, sizeof(entry) - written,
            ",\"imgpath\":\"%s\"", game->recentItem.imgpath);
    }

    snprintf(entry + written, sizeof(entry) - written,
        ",\"rompath\":\"%s\"}\n", game->recentItem.rompath);

    FILE *fp = fopen(FAVORITES_PATH, "a");
    if (fp != NULL) {
        fputs(entry, fp);
        fclose(fp);
    }

    return true;
}

#endif // GAME_SWITCHER_FAVORITES_H__
