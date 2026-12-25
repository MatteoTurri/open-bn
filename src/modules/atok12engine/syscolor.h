/*
 * The colors of what the engine writes: numbers that the client turns into the real ones.
 */

#ifndef ATOK12ENGINE_SYSCOLOR_H
#define ATOK12ENGINE_SYSCOLOR_H

/* The text being typed and its phrases: Cur = the one with the cursor, Mihen = not converted (mihenkan). */
extern short InputHenCol;
extern short HenBunCol;
extern short HenkanCol;
extern short MihenBunCol;
extern short InputHenCurCol;
extern short KoteiCol; /* in the fixed mode (kotei) */
extern short KoteiCurCol;
extern short KoteiBunCol;
extern short CommentBunCol;
extern short CommentCol;

/* The same, where they are written as numbers: CManager::CompositionInfoSet(). */
#define DISPCOL_INPUT 0
#define DISPCOL_MIHENBUN 3
#define DISPCOL_KOTEIBUN 8

/* The system line. Not used: InputCurCol, those of the candidates (Koho) and of the menus, MesegCol. */
extern short SysLineBackCol;
extern short CodHenCol; /* the character of the code that was typed */
extern short InputCol;
extern short InputCurCol;
extern short FocusKigoCol; /* the symbol with the cursor */
extern short KigoCol;      /* the other symbols */
extern short FocusKohoCol;
extern short JikohoCol;
extern short FocusMenuCol;
extern short MenuCol;
extern short HosokuCol; /* what is added (hosoku), as the code of a symbol */
extern short ErrMesCol;
extern short MesegCol;

/* The names of the modes. */
extern short RotModCol;
extern short KanModCol;
extern short HenModCol;
extern short KanSubModCol;
extern short KoteiModCol;
extern short GakuOffModCol;
extern short CodeModCol;
extern short HyokiCol; /* not used */

#endif
