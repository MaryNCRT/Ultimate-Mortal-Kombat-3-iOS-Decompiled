/* godot_tower.h -- the Godot version's own towers (godot/tower.gd).
 * Port, not in the binary. Included at the end of FrontEnd.c, beside
 * godot_select.h, whose two doors it shares (its keys start at 32).
 *
 * The towers are Godot's: stone, sky and light. FE_Task_Tower stays under them
 * as it is, for the opponents, the times, the camera's way, what is touched and
 * the fade, and what it draws is painted black: Godot adds the game's picture
 * over its own, so a message or the options still show. */

enum {                                  /* godot_select_get; godot/tower.gd has the same */
    TOWER_HERE = 32, TOWER_CAM, TOWER_STAGE = 36, TOWER_DESTINY, TOWER_PICK, TOWER_UP,
    TOWER_STATE, TOWER_STARTED, TOWER_FADE, TOWER_LOOK, TOWER_OPTIONS, TOWER_PAD
};

int set_menu_is_open(void);             /* settings_menu.c */
int pad_nav_device(void);               /* pad_nav.c */
void mods_skin_portrait(int id, char *out, size_t n);

/* 1: FE_Task_Tower is under Godot's towers */
int godot_tower_over(void)
{
    return godot_tower && CurrentTask == 3 && FE_CurrentTask == FEMAIN_TASK_TOWER;
}

static int tower_get(int k)
{
    switch (k) {
    case TOWER_HERE:    return CurrentTask == 3 && FE_CurrentTask == FEMAIN_TASK_TOWER;
    case TOWER_CAM: case TOWER_CAM + 1: case TOWER_CAM + 2:
                        return (int)(FECamPos[k - TOWER_CAM] * 100000.0f);
    case TOWER_STAGE:   return (int)Stage;
    case TOWER_DESTINY: return (int)Destiny;
    case TOWER_PICK:    return (int)DestinyToSelect;
    case TOWER_UP:      return (int)(MoveUpTower * 10000.0f);
    case TOWER_STATE:   return (int)TowerState;
    case TOWER_STARTED: return GameStarted != 0;
    case TOWER_FADE:    return (int)(FE_Fade * 1000.0f);
    case TOWER_LOOK:    return port_hd_look();
    case TOWER_OPTIONS: return set_menu_is_open();
    case TOWER_PAD:     return pad_nav_device() == 1;
    }
    return 0;
}

/* Who is in each window, and the player's own picture: a file Godot reads */
int godot_tower_list(const char *path)
{
    FILE *f = fopen(path, "wb");
    long colm, row;
    char own[160];
    int skin;

    if (!f)
        return 0;
    fputs("{\"cells\":[", f);
    for (colm = 0; colm < TOWER_COLUMNS; colm++)
        for (row = 0; row < colm + TOWER_BASE_ROWS; row++) {
            long i = colm * TOWER_STRIDE + row;
            fprintf(f, "%s[%d,%d,%d,%d]", i ? "," : "", (int)colm, (int)row, (int)OpponentTowerList[i],
                    EnduranceTowerList[i] != 0);
        }
    own[0] = 0;
    skin = PortSkinOf(0, Character1);
    if (skin > 0)
        mods_skin_portrait(skin, own, sizeof own);
    fprintf(f, "],\"who\":%d,\"palette\":%d,\"picture\":", (int)Character1, PortPaletteOf(0, Character1, -1));
    sel_text(f, own);
    fputs("}\n", f);
    return fclose(f) == 0;
}
