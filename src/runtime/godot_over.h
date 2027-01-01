/* godot_over.h -- the Godot version's own CONTINUE / GAME OVER screen
 * (godot/over.gd). Port, not in the binary. Included at the end of FrontEnd.c,
 * beside godot_tower.h; its keys in godot_select_get / _set start at 48.
 *
 * FE_Task_Continue_Screen stays under it: its countdown, what each answer does
 * and the fade are the game's. It only draws nothing and is told the answer.
 * FE_Task_Single_Player, a run that was left to go on with or drop, too. */

enum { OVER_ON = 48, OVER_DO, OVER_TIME, OVER_FADE, OVER_LOOK, OVER_ES, OVER_WHO, OVER_STAGE };     /* godot/over.gd has the same */

const char *port_language(void);         /* settings_menu.c */

/* 1: FE_Task_Continue_Screen is under Godot's; 2: FE_Task_Single_Player */
int godot_over_over(void)
{
    return !godot_over || CurrentTask != 3 ? 0 : FE_CurrentTask == 29 ? 1 : FE_CurrentTask == 2 ? 2 : 0;
}

static void over_set(int k, int v)
{
    if (k == OVER_ON)
        godot_over = v;
    if (k == OVER_DO && godot_over_over())      /* not kept for the next time */
        godot_over_do = v;
}

static int over_get(int k)
{
    const char *l = port_language();

    switch (k) {
    case OVER_ON:   return godot_over_over() ? (set_menu_is_open() ? 3 : godot_over_over()) : 0;    /* 3: the settings panel is on it */
    case OVER_TIME: return (int)(KontinueTime * 1000.0f);
    case OVER_FADE: return (int)(FE_Fade * 1000.0f);
    case OVER_LOOK: return port_hd_look();
    case OVER_ES:   return l && l[0] == 'E' && l[1] == 'S';
    case OVER_WHO:  return GameMode == FESP_MODE_SURVIVAL ? (int)SurvivalCharacter1 : -1;     /* -1: the run's own */
    case OVER_STAGE: return GameMode == FESP_MODE_SURVIVAL ? -(int)SurvivalStage : (int)Stage + 1;    /* under 0: fights won */
    }
    return 0;
}
