#ifndef LANG_H
#define LANG_H

/* Localized string table indices loaded from ENGLISH.HWT into gLangText[300]. */
enum {
    LANG_CUP_HOT_WHEELS        = 59,  /* "Hot Wheels Cup" */
    LANG_CUP_SECRET_CAR        = 60,  /* "Secret Car Cup" */
    LANG_CUP_TWINMILL          = 61,  /* "Twinmill Challenge" */
    LANG_MODE_PRACTICE         = 62,  /* "Practice" */
    LANG_MODE_PRACTICE_AIRTIME = 63,  /* "Practice Airtime" */
    LANG_MODE_EXHIBITION       = 64,  /* "Exhibition Race" */
    LANG_MODE_AIRTIME          = 65,  /* "Airtime Challenge" */
    LANG_CTRL_STEER_LEFT       = 70,  /* first of 13 control action labels */
    LANG_PLAYER                = 83,  /* "PLAYER" */
    LANG_EMPTY                 = 84,  /* "EMPTY" */
    LANG_PAK_TITLE             = 85,  /* "Controller Pak" */
    LANG_PAK_NOT_FOUND         = 86,  /* "Not Found." */
    LANG_PAK_CONT_NO_SAVE_1    = 87,  /* "Continue without saving" */
    LANG_PAK_CONT_NO_SAVE_2    = 88,  /* "to Controller Pak?" */
    LANG_RETRY                 = 89,  /* "Retry" */
    LANG_YES                   = 90,  /* "Yes" */
    LANG_PAK_NOTE_TITLE        = 91,  /* "Hot Wheels Note" */
    LANG_PAK_CREATE_NOTE       = 92,  /* "Create Note?" */
    LANG_NO                    = 93,  /* "No" */
    LANG_PAK_OTHER_ERR_1       = 94,  /* "Other Controller" */
    LANG_PAK_OTHER_ERR_2       = 95,  /* "Pak Error." */
    LANG_PRESS_START           = 96,  /* "Press Start!" */
    LANG_MYSTERY_CAR           = 97,  /* "MYSTERY CAR" */
    LANG_SONG                  = 98,  /* "Song" */
    LANG_CHOOSE                = 99,  /* "Choose" */
    LANG_CONTROLLER            = 100, /* "CONTROLLER" */
    LANG_DONE                  = 101, /* "DONE" */
    LANG_PLAYER_1              = 102, /* "PLAYER 1" */
    LANG_PLAYER_2              = 103, /* "PLAYER 2" */
    LANG_RACE                  = 110, /* "Race!" */
    LANG_ENTER_CUP             = 111, /* "Enter Cup!" */
    LANG_DEMO_MODE             = 214, /* "DEMO MODE" */
    LANG_DNF                   = 215, /* "DNF" */
    LANG_WRONG_WAY             = 216, /* "WRONG WAY" */
    LANG_POINTS                = 217, /* "Points" */
    LANG_UNKNOWN               = 218, /* "UNKNOWN" */
    LANG_PAK_WARN_NO_SAVE_1    = 221, /* "Warning: Game" */
    LANG_PAK_WARN_NO_SAVE_2    = 222, /* "Will Not Be Saved!" */
    LANG_PAK_FULL_1            = 225, /* "Full: Hot Wheels " */
    LANG_PAK_FULL_2            = 226, /* "Requires 1 Note and " */
    LANG_PAK_FULL_3            = 227, /* "28 Pages.  Continue?" */
    LANG_PAK_CHANGED_1         = 228, /* "Reinsert original" */
    LANG_PAK_CHANGED_2         = 229, /* "Controller Pak or" */
    LANG_PAK_DONT_SAVE         = 230, /* "Don't Save" */
    LANG_PASSWORD_FOR          = 232, /* "Password for" */
    LANG_CAR_LOCKED_1          = 236, /* "This car has not" */
    LANG_CAR_LOCKED_2          = 237, /* "been unlocked." */
    LANG_PASSWORD              = 238, /* "PASSWORD" */
    LANG_HAS_UNLOCKED          = 239, /* "Has Unlocked" */
    LANG_CUP_ROUND             = 258, /* "Round:" */
    LANG_CUP_OF                = 259, /* "of" */
    LANG_CUP_NOT_RANKED        = 260, /* "Not Yet Ranked" */
    LANG_CUP_RANK              = 261, /* "Cup Rank:" */
    LANG_DIFFICULTY            = 262, /* "Difficulty:" */
    LANG_STRATEGY              = 263, /* "Strategy:" */
    LANG_CURRENT_STANDINGS     = 264, /* "Current Standings" */
    LANG_CUP_VICTORY           = 265, /* "Cup Victory!" */
    LANG_HAS                   = 266, /* "Has" */
    LANG_MAD_SKILLS            = 267, /* "Mad Skills!" */
    LANG_TIME                  = 289, /* "TIME" */
    LANG_BEST                  = 290, /* "BEST" */
    LANG_SCORE                 = 291, /* "POINTS" */
    LANG_TURBO                 = 292, /* "Turbo" */
    LANG_TURBOS                = 293, /* "Turbos" */
    LANG_CONTINUE              = 299  /* "Continue" */
};

extern char *gLangText[];

#endif
