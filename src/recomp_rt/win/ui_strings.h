#ifndef GOLD_UI_STRINGS_H
#define GOLD_UI_STRINGS_H
#include "win.h"
#include <stdbool.h>
/* Original UI language selector (Config); database-name language is separate. */
enum UiLanguage {
    UI_ENGLISH = 0,
    UI_FRENCH = 2,
    UI_GERMAN,
    UI_ITALIAN,
    UI_SPANISH,
    UI_DANISH,
    UI_DUTCH,
    UI_NORWEGIAN,
    UI_PORTUGUESE,
    UI_SWEDISH,
};

static inline uint32_t ui_language(void)
{
    return rd32(g_mem, 0x9eb2dcu);
}

static inline bool ui_is_italian(void)
{
    return ui_language() == UI_ITALIAN;
}
static inline const char *ui_text(const char *english,const char *italian)
{return ui_is_italian() ? italian : english;}
static inline const char *ui_squad_name(unsigned team)
{static const char *const en[]={"First team","Reserves","Under 20","Under 18","Under 16","Under 14","Juniores U19","Allievi U17","Allievi U16","Giovanissimi U15","Giovanissimi U14","Esordienti U13","Esordienti U12","Pulcini U11","Pulcini U10","Primi Calci U9","Primi Calci U8","Piccoli Amici U7","Piccoli Amici U6"};
 static const char *const it[]={"Prima Squadra","Riserve","Under 20","Under 18","Under 16","Under 14","Juniores U19","Allievi U17","Allievi U16","Giovanissimi U15","Giovanissimi U14","Esordienti U13","Esordienti U12","Pulcini U11","Pulcini U10","Primi Calci U9","Primi Calci U8","Piccoli Amici U7","Piccoli Amici U6"};
 return team<19?ui_text(en[team],it[team]):"";}
static inline const char *ui_attribute_label(const char *label)
{
 static const char *const en[]={"Goalkeeping","Technical","Mental","Physical","One On Ones","Consistency","Adaptability","Big Matches","Corners","Dirtiness","Fitness","Injury Prone","Loyalty","Penalties","Versatility"};
 static const char *const it[]={"Portiere","Tecnici","Mentali","Fisici","Uno contro uno","Continuita'","Adattabilita'","Partite importanti","Calci d'angolo","Scorrettezza","Forma fisica","Propensione infortuni","Lealta'","Rigori","Versatilita'"};
 if(label)for(unsigned i=0;i<sizeof en/sizeof *en;i++)if(!strcmp(label,en[i]))return ui_text(en[i],it[i]);
 return label;
}
#endif
