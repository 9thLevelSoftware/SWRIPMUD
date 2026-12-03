/****************************************************************************
 * [S]imulated [M]edieval [A]dventure multi[U]ser [G]ame      |   \\._.//   *
 * -----------------------------------------------------------|   (0...0)   *
 * SMAUG 1.4 (C) 1994, 1995, 1996, 1998  by Derek Snider      |    ).:.(    *
 * -----------------------------------------------------------|    {o o}    *
 * SMAUG code team: Thoric, Altrag, Blodkai, Narn, Haus,      |   / ' ' \   *
 * Scryn, Rennard, Swordbearer, Gorog, Grishnakh, Nivek,      |~'~.VxvxV.~'~*
 * Tricops and Fireblade                                      |             *
 * ------------------------------------------------------------------------ *
 * 			Gorog's Revenge on Unruly Bastards		    *
 ****************************************************************************/

#include <sys/types.h>
#include <sys/stat.h>
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <algorithm>
#include <fstream>
#include <sstream>
#include "mud.h"

		
#define  MAX_DISPLAY_LINES  14000      /* Size of Sort Array             */
#define  MAX_NAME_LENGTH       13
#define  MAX_SITE_LENGTH       16
#define  MAX_FIELD_LENGTH      20
#define  MAX_NUM_OPS           32
#define  GR_NUM_FIELDS         12

enum go_num_field
{
   OCOUNT = 0, OVNUM, OTYPE, OLEVEL, OWEAR, OAVG, OHR, ODR, OHP, OMP, OMV, OAC,
   OSTR, ODEX, OCON, OWIS, OINT, OCHA, OLUCK,
   OSAV0, OSAV1, OSAV2, OSAV3, OSAV4,
   GO_NUM_NUMERIC_FIELDS
};

enum go_str_field
{
   CNAME = 0, ONAME,
   GO_NUM_STR_FIELDS
};

#define  GO_NUM_FIELDS         (GO_NUM_NUMERIC_FIELDS + GO_NUM_STR_FIELDS)
//#define  UMIN(a, b)            ((a) < (b) ? (a) : (b))

typedef  struct gr_struct       GR_STRUCT;
typedef  struct go_struct       GO_STRUCT;

int get_otype( char *type );    /* fun prototype for fun in build.c */

struct field_struct         /* field table - info re each field          */
{
   char    nam [MAX_FIELD_LENGTH];
   bool    num;             /* is field numeric or char string?          */
}  gr_fd [GR_NUM_FIELDS], go_fd [GO_NUM_FIELDS];

struct                      /* operand table - info about each operand   */
{
   int             field;
   int             op;
   long            nval;        /* value for numeric operands            */
   char            sval [MAX_FIELD_LENGTH];
   bool            num;		/* is field numeric or char string?      */
}  gr_op [MAX_NUM_OPS];         /* the above field is stored here as     */
				/* well as in "fields" for readability   */
struct                          /* operand table - info about each op    */
{
   int             field;
   int             op;
   short           nval;        /* value for numeric operands            */
   char            sval [MAX_FIELD_LENGTH];
   bool            num;		/* is field numeric or char string?      */
}  go_op [MAX_NUM_OPS];

enum gr_field_type          /* enumerates the fields in the input record */
   {name, sex, plrclass, race, level, room, gold, clan, council,
    site, last, pkill};

struct  gr_struct               /* input record containing pfile info    */
{
   char    name [MAX_NAME_LENGTH];
   char    sex;
   char    plrclass;
   char    race;
   char    level;
   short   room;
   long    gold;
   char    clan;
   char    council;
   char    site [MAX_SITE_LENGTH];
   long    last;
   char    pkill;
};

struct  go_struct                /* input record containing object data  */
{
short  n[GO_NUM_NUMERIC_FIELDS];
char  *s[GO_NUM_STR_FIELDS];
};

/*
 * Sort function used by rgrub to sort integers
 */

int rgrub_int_comp(const void *i, const void *j)
{
return *(int*)i - *(int*)j;
}

/*
 * Displays the help screen for the "rgrub" command
 */
void rgrub_help (CHAR_DATA *ch)
{
send_to_char( "Syntax:\n", ch);
send_to_char( "rgrub st n lo hi - sector type search.\n"
   "   list room vnums between lo and hi that match n.\n", ch );
send_to_char( "   e.g. rgrub st 6 901 969 - list all rooms in Olympus\n"
   "      that are sectortype 6.\n", ch );
send_to_char( "   e.g. rgrub st 2 - list all rooms sectortype 2.\n", ch );
}

void do_rgrub (CHAR_DATA *ch, char *argument)
{
std::string arg1; 
std::string arg2; 
std::string arg3; 
std::string arg4; 
std::string argstr = argument;

argstr = one_argument (argstr, arg1);
argstr = one_argument (argstr, arg2);
argstr = one_argument (argstr, arg3);
argstr = one_argument (argstr, arg4);

if (!str_cmp(arg1, "st"))
{
   #define RGRUB_ST_MAX_SIZE 5000
   ROOM_INDEX_DATA *pRoom;
   int match, lo, hi, hit_cou, cou, vnum[RGRUB_ST_MAX_SIZE];

   if (arg2.empty())                                   /* empty arg gets help scrn */
   {
      rgrub_help(ch);
      return;
   }
   else match = strtoi (arg2);

   hit_cou = 0;                                 /* number of vnums found */
   lo = (!arg3.empty()) ? strtoi (arg3) : 0;
   hi = (!arg4.empty()) ? strtoi (arg4) : 32767;

   ch_printf (ch, "\nRoom Vnums\n");
   GameContext *ctx = resolve_game_context(ch->game);
   for (cou = 0; cou < MAX_KEY_HASH; cou++)
   {
      if ( ctx->room_index_hash[cou] )
         for (pRoom = ctx->room_index_hash[cou]; pRoom; pRoom = pRoom->next)
         {
            if (pRoom->vnum >= lo && pRoom->vnum <= hi)
            {
            if ( match == pRoom->sector_type && hit_cou < RGRUB_ST_MAX_SIZE)
               vnum[hit_cou++] = pRoom->vnum;
            }
         }
   }
   qsort(vnum, hit_cou, sizeof(int), rgrub_int_comp);      /* sort vnums    */
   for (cou=0; cou<hit_cou; cou++)
       ch_printf (ch, "%5d %6d\n", cou+1, vnum[cou]);   /* display vnums */
   return;
}
else
{
   rgrub_help(ch);
   return;
}
}

short go_wear_ext (long arg)    /* extract bit set in arg ignoring pos 1 */
{
  short cou;
  if ( arg <= 1 ) return arg;
  for (cou=1; cou<=31; cou++)
     if ( arg & ( (unsigned long) 1 << cou ) ) return cou + 1;
  return -1;
}

int go_strcmp( const char *astr, const char *bstr )
{
    int i;
    for ( ; *astr || *bstr; astr++, bstr++ )
    {
        i=LOWER(*astr)-LOWER(*bstr);
        if ( i ) return i;
    }
    return 0;
}

void go_init (void)
{
  int cou;

  for (cou=0; cou<GO_NUM_FIELDS; cou++)
      go_fd[cou].num=TRUE;
  go_fd[GO_NUM_NUMERIC_FIELDS + CNAME].num=FALSE;
  go_fd[GO_NUM_NUMERIC_FIELDS + ONAME].num=FALSE;

  SPRINTF(go_fd[OCOUNT].nam, "count");
  SPRINTF(go_fd[OVNUM ].nam, "vnum" );
  SPRINTF(go_fd[OTYPE ].nam, "type" );
  SPRINTF(go_fd[OLEVEL].nam, "level");
  SPRINTF(go_fd[OWEAR ].nam, "wear" );
  SPRINTF(go_fd[OAVG  ].nam, "avg"  );
  SPRINTF(go_fd[OHR   ].nam, "hr"   );
  SPRINTF(go_fd[ODR   ].nam, "dr"   );
  SPRINTF(go_fd[OHP   ].nam, "hp"   );
  SPRINTF(go_fd[OMP   ].nam, "mp"   );
  SPRINTF(go_fd[OMV   ].nam, "mv"   );
  SPRINTF(go_fd[OAC   ].nam, "ac"   );
  SPRINTF(go_fd[OSTR  ].nam, "str"  );
  SPRINTF(go_fd[ODEX  ].nam, "dex"  );
  SPRINTF(go_fd[OCON  ].nam, "con"  );
  SPRINTF(go_fd[OWIS  ].nam, "wis"  );
  SPRINTF(go_fd[OINT  ].nam, "int"  );
  SPRINTF(go_fd[OCHA  ].nam, "cha"  );
  SPRINTF(go_fd[OLUCK ].nam, "luck" );
  SPRINTF(go_fd[OSAV0 ].nam, "sav0" );
  SPRINTF(go_fd[OSAV1 ].nam, "sav1" );
  SPRINTF(go_fd[OSAV2 ].nam, "sav2" );
  SPRINTF(go_fd[OSAV3 ].nam, "sav3" );
  SPRINTF(go_fd[OSAV4 ].nam, "sav4" );
  SPRINTF(go_fd[GO_NUM_NUMERIC_FIELDS + CNAME].nam, "cname" );
  SPRINTF(go_fd[GO_NUM_NUMERIC_FIELDS + ONAME].nam, "name" );
}

const char *go_otype_to_disp (int arg)
{
  switch ( arg )
  {
     case ITEM_NONE:           return "nn";
     case ITEM_LIGHT:          return "lt";
     case ITEM_SCROLL:         return "sc";
     case ITEM_WAND:           return "wa";
     case ITEM_STAFF:          return "st";
     case ITEM_WEAPON:         return "wp";
     case ITEM_TREASURE:       return "tr";
     case ITEM_ARMOR:          return "ar";
     case ITEM_POTION:         return "po";
     case ITEM_ROPE:           return "rp";
     case ITEM_FURNITURE:      return "fu";
     case ITEM_TRASH:          return "th";
     case ITEM_CONTAINER:      return "cn";
     case 16:                  return "no"; /* retired ITEM_NOTE */
     case ITEM_DRINK_CON:      return "dc";
     case ITEM_KEY:            return "ky";
     case ITEM_FOOD:           return "fo";
     case ITEM_MONEY:          return "mn";
     case ITEM_PEN:            return "pn";
     case ITEM_BOAT:           return "bn";
     case ITEM_CORPSE_NPC:     return "mc";
     case ITEM_CORPSE_PC:      return "pc";
     case ITEM_FOUNTAIN:       return "fn";
     case ITEM_PILL:           return "pi";
     case ITEM_BLOOD:          return "bl";
     case ITEM_BLOODSTAIN:     return "bs";
     case ITEM_SCRAPS:         return "sr";
     case ITEM_FIRE:           return "fr";
     case ITEM_BOOK:           return "bk";
     case ITEM_SWITCH:         return "sw";
     case ITEM_LEVER:          return "lv";
     case ITEM_PULLCHAIN:      return "pl";
     case ITEM_BUTTON:         return "bt";
     case ITEM_TRAP:           return "tp";
     case ITEM_MAP:            return "mp";
     case ITEM_PORTAL:         return "pt";
     case ITEM_PAPER:          return "pp";
     case ITEM_TINDER:         return "ti";
     case ITEM_LOCKPICK:       return "lp";
     case ITEM_OIL:            return "oi";
     case ITEM_FUEL:           return "fl";
     case ITEM_AMMO:           return "am";
     case ITEM_SHOVEL:         return "sh";
     case ITEM_SALVE:          return "sa";
     case ITEM_RAWSPICE:       return "rs";
     case ITEM_LENS:           return "ln";
     case ITEM_CRYSTAL:        return "cr";
     case ITEM_DURAPLAST:      return "dp";
     case ITEM_BATTERY:        return "ba";
     case ITEM_TOOLKIT:        return "tk";
     case ITEM_DURASTEEL:      return "ds";
     case ITEM_OVEN:           return "ov";
     case ITEM_MIRROR:         return "mr";
     case ITEM_CIRCUIT:        return "ci";
     case ITEM_SUPERCONDUCTOR: return "su";
     case ITEM_COMLINK:        return "cm";
     case ITEM_MEDPAC:         return "md";
     case ITEM_FABRIC:         return "fb";
     case ITEM_RARE_METAL:     return "rm";
     case ITEM_MAGNET:         return "mg";
     case ITEM_THREAD:         return "td";
     case ITEM_SPICE:          return "sp";
     case ITEM_SMUT:           return "sm";
     case ITEM_DEVICE:         return "dv";
     case ITEM_SPACECRAFT:     return "ss";
     case ITEM_GRENADE:        return "gr";
     case ITEM_LANDMINE:       return "lm";
     case ITEM_GOVERNMENT:     return "gv";
     case ITEM_DROID_CORPSE:   return "dr";
     case ITEM_BOLT:           return "bo";
     case ITEM_SCOPE:          return "so";
     case ITEM_FIGHTERCOMP:    return "fc";
     case ITEM_MIDCOMP:        return "mi";
     case ITEM_CAPITALCOMP:    return "cc";
     case ITEM_CHEMICAL:       return "ch";
     case ITEM_DISGUISE:       return "dg";
     case ITEM_DIS_FABRIC:     return "df";
     case ITEM_HAIR:           return "hr";
     case ITEM_STUNGRENADE:    return "sg";
     case ITEM_CARGO:          return "cg";
     case ITEM_TRACKINGDEVICE: return "tv";
     default:                  return "??";
  }
}

char *owear_to_disp (short arg)
{
  static char owear_disp[23][3] =
     { "??", "ta", "fi", "ne", "bo", "he", "le", "fe", "ha", "ar",
       "sh", "ab", "wa", "wr", "wi", "ho", "du", "ea", "ey", "mi",
       "fl", "ov", "di" };

  arg = ( arg<0 || arg>=23 ) ? 0 : arg;
  return owear_disp[ arg ];
}

int owear_to_num (char *arg)
{
  if ( !strcmp( arg, "take"     ) ) return  1;
  if ( !strcmp( arg, "finger"   ) ) return  2;
  if ( !strcmp( arg, "neck"     ) ) return  3;
  if ( !strcmp( arg, "body"     ) ) return  4;
  if ( !strcmp( arg, "head"     ) ) return  5;
  if ( !strcmp( arg, "legs"     ) ) return  6;
  if ( !strcmp( arg, "feet"     ) ) return  7;
  if ( !strcmp( arg, "hands"    ) ) return  8;
  if ( !strcmp( arg, "arms"     ) ) return  9;
  if ( !strcmp( arg, "shield"   ) ) return 10;
  if ( !strcmp( arg, "about"    ) ) return 11;
  if ( !strcmp( arg, "waist"    ) ) return 12;
  if ( !strcmp( arg, "wrist"    ) ) return 13;
  if ( !strcmp( arg, "wield"    ) ) return 14;
  if ( !strcmp( arg, "hold"     ) ) return 15;
  if ( !strcmp( arg, "dual"     ) ) return 16;
  if ( !strcmp( arg, "ears"     ) ) return 17;
  if ( !strcmp( arg, "eyes"     ) ) return 18;
  if ( !strcmp( arg, "missile"  ) ) return 19;
  if ( !strcmp( arg, "floating" ) ) return 20;
  if ( !strcmp( arg, "over"     ) ) return 21;
  if ( !strcmp( arg, "disguise" ) ) return 22;
  return 0;
}
	
int go_fnam_to_num ( char *arg )
{
  int cou;
  
  for (cou=0; cou<GO_NUM_FIELDS; cou++)
      if ( !strcmp(arg, go_fd[cou].nam) )
         return cou;
  return -1;
}

/*
 * Generalized sort function.
 * Sorts either ascending or descending.
 * Sorts an array containing either numbers or strings.
 * 1st parm is a pointer to an array of structures.
 * 2nd parm indicates the starting position within the record
 * 3rd parm indicates the first record in the sort range
 * 4th parm indicates the last  record in the sort range
 *     e.g. the array may contain 100 records but we may wish to sort
 *     only the first fifty.
 * 5th parm is n_s - number/string - TRUE is number - FALSE is string
 * 6th parm is direction - TRUE is ascending - FALSE is descending
 */
void go_sort( CHAR_DATA *ch, GO_STRUCT **p,
        int ind, int left, int right, bool n_s, bool sor_dir )
{
  GO_STRUCT *swap;
  int i=left, j=right, testn = 0;
  static char tests[ MAX_STRING_LENGTH ];

  if ( left < 0 || left >= right ) return;
  right = UMIN(right, MAX_DISPLAY_LINES - 1);

  if ( n_s )
     testn = p[left]->n[ind];
  else
     SPRINTF( tests, "%s", p[left]->s[ind] );

  do
  {
     if ( n_s )
     {
        if ( sor_dir )
           while (p[i]->n[ind] < testn) i++;
        else
           while (p[i]->n[ind] > testn) i++;
        if ( sor_dir )
           while (testn < p[j]->n[ind]) j--;
        else
           while (testn > p[j]->n[ind]) j--;
     }
     else
     {
        if ( sor_dir )
           while ( strcmp( p[i]->s[ind], tests) < 0 ) i++;
        else
           while ( strcmp( p[i]->s[ind], tests) > 0 ) i++;
        if ( sor_dir )
           while ( strcmp( tests, p[j]->s[ind]) < 0 ) j--;
        else
           while ( strcmp( tests, p[j]->s[ind]) > 0 ) j--;
     }

     if (i <= j) { swap=p[i]; p[i] = p[j]; p[j] = swap; i++; j--; }
  } while (i <= j);

if (left < j)  go_sort (ch, p, ind, left,  j, n_s, sor_dir );
if (i < right) go_sort (ch, p, ind, i, right, n_s, sor_dir );
}

void go_accum_aff (GO_STRUCT *r, int loc, int mod)
{
switch (loc)
  {
     case APPLY_HITROLL       : {r->n[OHR]  += mod; break;}
     case APPLY_DAMROLL       : {r->n[ODR]  += mod; break;}
     case APPLY_HIT           : {r->n[OHP]  += mod; break;}
     case APPLY_MANA          : {r->n[OMP]  += mod; break;}
     case APPLY_MOVE          : {r->n[OMV]  += mod; break;}
     case APPLY_AC            : {r->n[OAC]  += mod; break;}
     case APPLY_STR           : {r->n[OSTR] += mod; break;}
     case APPLY_DEX           : {r->n[ODEX] += mod; break;}
     case APPLY_CON           : {r->n[OCON] += mod; break;}
     case APPLY_WIS           : {r->n[OWIS] += mod; break;}
     case APPLY_INT           : {r->n[OINT] += mod; break;}
     case APPLY_CHA           : {r->n[OCHA] += mod; break;}
     case APPLY_LCK           : {r->n[OLUCK]+= mod; break;}
     case APPLY_SAVING_POISON : {r->n[OSAV0]+= mod; break;}
     case APPLY_SAVING_ROD    : {r->n[OSAV1]+= mod; break;}
     case APPLY_SAVING_PARA   : {r->n[OSAV2]+= mod; break;}
     case APPLY_SAVING_BREATH : {r->n[OSAV3]+= mod; break;}
     case APPLY_SAVING_SPELL  : {r->n[OSAV4]+= mod; break;}
  }
}

void display_operand_table (CHAR_DATA *ch, int op_num)
{
  int cou;
  char opn[7][3] = {"eq", "ne", "su", "ge", "gt", "le", "lt"};

  if ( op_num < 0 )
     op_num = 0;
  op_num = UMIN(op_num, MAX_NUM_OPS);

  pager_printf (ch, "OPERAND TABLE\n");
  for(cou=0; cou < op_num; cou++)
  {
     const char *fname = ( go_op[cou].field >= 0 && go_op[cou].field < GO_NUM_FIELDS )
                         ? go_fd[go_op[cou].field].nam : "??";
     const char *opname = ( go_op[cou].op >= 0 && go_op[cou].op < 7 )
                          ? opn[go_op[cou].op] : "??";
     if ( go_op[cou].num)
        pager_printf (ch,
        "%2d %-7s %2s %10d\n", cou+1, fname,
           opname, go_op[cou].nval);
     else
        pager_printf (ch, "%2d %-7s %2s %s\n",
        cou+1, fname,
           opname, go_op[cou].sval);
  }
}

/*
 *  Store operand's operator and value in operand table.
 */
bool go_parse_operator (CHAR_DATA *ch, char *pch, int *op_num)
{
  enum op_type {EQ, NE, SU, GE, GT, LE, LT};
  int  cou;
  char opstr [7][3] = { "=", "!=", "<>", ">=", ">", "<=", "<" };

  if ( !op_num || *op_num < 0 || *op_num >= MAX_NUM_OPS )
  {
     pager_printf(ch, "Sorry. You have entered more than %d operands.\n", MAX_NUM_OPS);
     return FALSE;
  }

  go_op[*op_num].op = -1;
  for (cou=0; cou<7; cou++)
      if ( !str_prefix(opstr[cou], pch) )
         {
         go_op[*op_num].op = cou;
         break;
         }
  if ( go_op[*op_num].op < 0 )
     {pager_printf(ch, "Invalid operator: %s\n", pch); return FALSE;}
  if ( go_op[*op_num].op==EQ || go_op[*op_num].op==GT
  ||   go_op[*op_num].op==LT )
     pch++;
  else pch+=2;                              /* advance to operand value */
  if ( *pch=='\0' )
     {pager_printf(ch, "Value is missing from operand.\n"); return FALSE;}

  if ( go_fd[ go_op[ *op_num ].field ].num )
  {
     go_op[*op_num].num  = TRUE;
     if ( isdigit(static_cast<unsigned char>(*pch))
     ||   ( (*pch == '-' || *pch == '+') && isdigit(static_cast<unsigned char>(pch[1])) ) )
        go_op[*op_num].nval = atoi ( pch );
     else
     if ( go_op[*op_num].field == OTYPE )
          go_op[*op_num].nval = get_otype( (const char*)pch ); /* user entered token */
     else
     if ( go_op[*op_num].field == OWEAR )
          go_op[*op_num].nval = owear_to_num( pch ); /* user entered token */
     else
     {
          go_op[*op_num].nval = 0;
          pager_printf(ch, "Invalid numeric value: %s\n", pch);
          return FALSE;
     }
  }
  else
  {
     go_op[*op_num].num  = FALSE;

     if ( strlen(pch) >= MAX_FIELD_LENGTH )
     {
        pager_printf(ch, "Char string is too long:%s\n", pch);
        return FALSE;
     }
     SPRINTF ( go_op[*op_num].sval, "%s", pch );      /* store str value in table */
  }
  (*op_num)++;                            /* operand now stored in table */
  return TRUE;
}

/*
 * Store operand's field name in the operand table.
 */
bool go_parse_operand( CHAR_DATA *ch, const std::string &arg_in, int *op_num, int *sor_ind,
        bool *sor_dir, bool *or_sw, bool *np_sw, bool *nm_sw, bool *ng_sw,
        bool *do_sw, bool *d2_sw )
{
    std::string arg = arg_in;

    if ( arg == "or" ) return *or_sw = TRUE;
    if ( arg == "np" ) return *np_sw = TRUE;
    if ( arg == "nm" ) return *nm_sw = TRUE;
    if ( arg == "ng" ) return *ng_sw = TRUE;
    if ( arg == "do" ) return *do_sw = TRUE;
    if ( arg == "d2" ) return *d2_sw = TRUE;

    if ( !arg.empty() && (arg[0] == '+' || arg[0] == '-') )
    {
        *sor_dir = (arg[0] == '+') ? TRUE : FALSE;

        std::string pch = arg.substr(1);

        if ( pch.empty() )
        {
            pager_printf(ch, "Sorry. Missing sort field: %s\n", arg.c_str());
            return FALSE;
        }

        if ( (*sor_ind = go_fnam_to_num(pch.data())) == -1 )
        {
            pager_printf(ch, "Sorry. Invalid sort field: %s\n", arg.c_str());
            return FALSE;
        }

        return TRUE;
    }

    for ( int cou = 0; cou < GO_NUM_FIELDS; cou++ )   /* check field name */
    {
        if ( !str_prefix( go_fd[cou].nam, arg.c_str() ) )
        {
            if ( !op_num || *op_num < 0 || *op_num >= MAX_NUM_OPS )
            {
                pager_printf(ch, "Sorry. You have entered more than %d operands.\n", MAX_NUM_OPS);
                return FALSE;
            }
            std::string rest = arg.substr( strlen(go_fd[cou].nam) );

            go_op[*op_num].field = cou;

            if ( !go_parse_operator( ch, rest.data(), op_num ) )
                return FALSE;

            return TRUE;
        }
    }

    pager_printf(ch, "Sorry. Invalid field name: %s\n", arg.c_str());
    return FALSE;
}

/*
 * Evaluate one string criteria
 */
bool go_eval_str (const char *lval, int op, const char *rval)
{
  enum op_type {EQ, NE, SU, GE, GT, LE, LT};
  switch (op)
  {
     case EQ: if ( !str_cmp(lval, rval) ) return TRUE;
              else return FALSE;
     case NE: if (  str_cmp(lval, rval) ) return TRUE;
              else return FALSE;
     case GT: if (  go_strcmp(lval, rval) >  0 ) return TRUE;
              else return FALSE;
     case GE: if (  go_strcmp(lval, rval) >= 0 ) return TRUE;
              else return FALSE;
     case LT: if (  go_strcmp(lval, rval) <  0 ) return TRUE;
              else return FALSE;
     case LE: if (  go_strcmp(lval, rval) <= 0 ) return TRUE;
              else return FALSE;
     case SU: if ( strstr(lval, rval) ) return TRUE;
              else return FALSE;
  }
  return FALSE;
}

/*
 * Evaluate one numeric criteria
 */
bool go_eval_num (long lval, int op, long rval)
{
  enum op_type {EQ, NE, SU, GE, GT, LE, LT};
  switch (op)
  {
     case EQ: return lval == rval;
     case NE: return lval != rval;
     case GE: return lval >= rval;
     case GT: return lval >  rval;
     case LE: return lval <= rval;
     case LT: return lval <  rval;
     default: return FALSE;
  }
}

/*
 * Evaluate one input record to see if it matches all search criteria
 */
bool go_eval_and (CHAR_DATA *ch, GO_STRUCT *r, int op_num)
{
  (void)ch;
  int  cou;

  for (cou=0; cou<op_num; cou++)
  {
      if ( go_op[cou].field <= OSAV4 )
      {
         if ( !go_eval_num
               (r->n[go_op[cou].field], go_op[cou].op, go_op[cou].nval) )
            return FALSE;
         else continue;
      }
      else
      {
         if ( !go_eval_str(
                 r->s[go_op[cou].field-OSAV4-1], go_op[cou].op, 
                      go_op[cou].sval) )
           return FALSE;
        else continue;
     }
  }
  return TRUE;
}

/*
 * Evaluate one input record to see if it matches any search criteria
 */
bool go_eval_or (CHAR_DATA *ch, GO_STRUCT *r, int op_num)
{
  (void)ch;
  int  cou;
  for (cou=0; cou<op_num; cou++)
  {
      if ( go_op[cou].field <= OSAV4 )
      {
         if ( go_eval_num( r->n[ go_op[cou].field ], go_op[cou].op,
              go_op[cou].nval ) )
            return TRUE;
         else continue;
     }
     else
     {
        if ( go_eval_str( r->s[go_op[cou].field-OSAV4-1], go_op[cou].op, 
                          go_op[cou].sval) )
           return TRUE;
        else continue;
     }
  }
  return FALSE;
}

void go_display( CHAR_DATA *ch, int dis_num, int tot_match, bool d2_sw,
                 GO_STRUCT **p)
{
  GO_STRUCT r;
  int cou, lim;
  char pri_cname[MAX_NAME_LENGTH];
  char pri_oname[MAX_NAME_LENGTH];

  if ( tot_match > 0 && dis_num > 0 )          /* print title if app  */
  {
  if ( !d2_sw )
      pager_printf(ch,
         "\n%-12s%3s %5s %2s %-12s %2s %2s %2s %2s %2s %3s %3s %3s %3s "
         "%13s\n",
         "Character", "Cou", "OVnum", "Lv", "OName", "Ty", "We",
         "Av", "Hr", "Dr", "Hp", "Mp", "Mv", "AC", "S D C W I C L");
  else
      pager_printf(ch,
         "\n%-12s%3s %5s %2s %-12s %2s %2s %2s %2s %2s %3s %3s %3s %2s "
         "%2s %2s %2s %2s\n",
         "Character", "Cou", "OVnum", "Lv", "OName", "Ty", "We",
         "Av", "Hr", "Dr", "Hp", "Mp", "Mv", "S0", "S1", "S2", "S3", "S4");
   }
   lim = UMIN(tot_match, dis_num);

   for ( cou=0; cou<lim; cou++)
   {
      r = *p[cou];
      strncpy( pri_cname, r.s[CNAME], MAX_NAME_LENGTH - 1);
      pri_cname[ MAX_NAME_LENGTH - 1] = '\0';
      strncpy( pri_oname, r.s[ONAME], MAX_NAME_LENGTH - 1);
      pri_oname[ MAX_NAME_LENGTH - 1] = '\0';
      if ( !d2_sw )
         pager_printf(ch,
            "%-12s%3d %5d%3d %-12s %2s %2s%3d%3d%3d%4d%4d%4d%4d"
            "%2d%2d%2d%2d%2d%2d%2d\n", 
            pri_cname, r.n[OCOUNT], r.n[OVNUM], r.n[OLEVEL],
            pri_oname, go_otype_to_disp( r.n[OTYPE] ),
            owear_to_disp( r.n[OWEAR] ),
            r.n[OAVG], r.n[OHR], r.n[ODR],
            r.n[OHP], r.n[OMP], r.n[OMV], r.n[OAC], r.n[OSTR], r.n[ODEX],
            r.n[OCON], r.n[OWIS], r.n[OINT], r.n[OCHA], r.n[OLUCK]);
      else
         pager_printf(ch,
            "%-12s%3d %5d%3d %-12s %2s %2s%3d%3d%3d%4d%4d%4d%3d"
            "%3d%3d%3d%3d\n", 
            pri_cname, r.n[OCOUNT], r.n[OVNUM], r.n[OLEVEL],
            pri_oname, go_otype_to_disp( r.n[OTYPE] ),
            owear_to_disp( r.n[OWEAR] ),
            r.n[OAVG], r.n[OHR], r.n[ODR],
            r.n[OHP], r.n[OMP], r.n[OMV], r.n[OSAV0], r.n[OSAV1], r.n[OSAV2],
            r.n[OSAV3], r.n[OSAV4]);
  }
  if (tot_match == 0 )
     pager_printf(ch, "Zero matches were found.\n");
  else pager_printf(ch,
    "%5d matches in total.\n", tot_match);
}

/*
 * Find the name of the character and object and place in record
 * The name of the object is easy ... but the name of the character
 * proved to be one of the most difficult and frustrating aspects ot
 * this function. F.Y.I - if an object is not "carried_by" someone,
 * it could be on the ground ... but ... growl ... it could also be
 * in a container carried by someone - or in a container on the ground.
 */
bool go_read_names( CHAR_DATA *ch, OBJ_DATA *po, GO_STRUCT *r, bool np_sw, 
                    bool nm_sw, bool ng_sw )
{
  OBJ_DATA *pt;
  static char ground[] = "(none)";
  static char ack[] = "(error in data structure)";


  r->s[ONAME] = ( po->name ) ? po->name : ack;  /* set object name */

  if ( po->carried_by )                  /* it's being carried by a char */
  {
     if ( get_trust(ch) < po->carried_by->top_level ) return FALSE;
     if ( nm_sw &&  IS_NPC(po->carried_by) ) return FALSE;
     if ( np_sw && !IS_NPC(po->carried_by) ) return FALSE;
     r->s[CNAME] = po->carried_by->name;
  }
  else if ( po->in_obj )                 /* it's in a container          */
  {
     pt = po;
     while( pt->in_obj )
            pt=pt->in_obj;
     if ( pt->carried_by && get_trust(ch) < pt->carried_by->top_level )
        return FALSE;
     if ( pt->carried_by && nm_sw &&  IS_NPC(pt->carried_by) )
        return FALSE;
     if ( pt->carried_by && np_sw && !IS_NPC(pt->carried_by) )
        return FALSE;
     if ( pt->carried_by ) r->s[CNAME] = pt->carried_by->name;
     else
     {
     if ( ng_sw ) return FALSE;
     r->s[CNAME] = ground;
     }
  }
  else if ( !po->in_obj )                /* it's on the ground           */
  {
     if ( ng_sw ) return FALSE;
     r->s[CNAME] = ground;
  }
  return TRUE;
}

bool go_read( CHAR_DATA *ch, int dis_num, int op_num, int sor_ind,
            bool sor_dir, bool or_sw, bool np_sw, bool nm_sw, bool ng_sw,
            bool d2_sw )
{
  OBJ_INDEX_DATA  *px;
  OBJ_DATA        *po;
  AFFECT_DATA     *pa;
  GO_STRUCT         r;                 /* input (physical record)         */
  std::vector<GO_STRUCT> records(MAX_DISPLAY_LINES);
  std::vector<GO_STRUCT *> pointers(MAX_DISPLAY_LINES);
  int  tot_match = 0;                  /* total records matched           */
  bool res;                            /* result of a boolean exp         */
  int ind;			       /* indicates the sort field        */


  for (po=resolve_game_context(ch->game)->first_object; po; po=po->next)   /* Loop through all objects   */
  {
      memset(&r, 0, sizeof r);
      if ( !go_read_names( ch, po, &r, np_sw, nm_sw, ng_sw ) )
         continue;
      px          = po->pIndexData;
      r.n[OCOUNT] = po->count;
      r.n[OVNUM]  = px->vnum;
      r.n[OTYPE]  = po->item_type;
      r.n[OLEVEL] = po->level;
      r.n[OWEAR]  = go_wear_ext( bitset_to_int(po->wear_flags) );
      r.n[OAVG]   = (po->item_type == ITEM_WEAPON) ?
                    (po->value[1] + po->value[2])/2 : 0;
      for (pa=px->first_affect; pa; pa=pa->next)
          go_accum_aff (&r, pa->location, pa->modifier);
      for (pa=po->first_affect; pa; pa=pa->next)
          go_accum_aff (&r, pa->location, pa->modifier);
     res = or_sw ? go_eval_or(ch, &r, op_num) : go_eval_and(ch, &r, op_num);

     if ( res )                             /* record is a match         */
     {
        if ( dis_num > 0 && tot_match < MAX_DISPLAY_LINES )
        {
           records[tot_match] = r;
           pointers[tot_match] = &records[tot_match];
        }
        tot_match++;
     }
  }
  ind = ( sor_ind<=OSAV4 ) ? sor_ind : sor_ind - OSAV4 - 1;

  if ( tot_match > 1 && dis_num > 0 )
     go_sort( ch, pointers.data(), ind, 0, UMIN((tot_match - 1), MAX_DISPLAY_LINES - 1),
              ( sor_ind <= OSAV4 ), sor_dir );

  go_display( ch, dis_num, tot_match, d2_sw, pointers.data() );
  return TRUE;
}

void do_ogrub (CHAR_DATA *ch, char *argument)
{
  std::string arg1;
  std::string argstr = argument;
  int  dis_num;                            /* display lines requested     */
  int  op_num = 0;                         /* num of operands on cmd line */
  int  sor_ind  = OVNUM;                   /* sort indicator              */
  bool or_sw    = FALSE;                   /* or search criteria          */
  bool sor_dir  = 1;                       /* sort indicator              */
  bool np_sw    = FALSE;                   /* no players                  */
  bool nm_sw    = FALSE;                   /* no mobs                     */
  bool ng_sw    = FALSE;                   /* no ground objs              */
  bool do_sw    = FALSE;                   /* display operand table       */
  bool d2_sw    = FALSE;                   /* alternate display format    */

  memset(go_op, 0, sizeof(go_op));
  go_init();                              /* initialize data structures  */
  argstr = one_argument (argstr, arg1);
  if ( arg1.empty() )
  {
     pager_printf(ch, "Syntax: ogrub <num of lines> <sort order> [keywords] [operands].\n");
     return;
  }
  if ( isdigit(static_cast<unsigned char>(*arg1.c_str())) )        /* first arg is number of display lines   */
     dis_num = strtoi(arg1);
  else
  {
     pager_printf(ch, "You did not specify the number of display lines.\n");
     return;
  }
  if ( dis_num > MAX_DISPLAY_LINES )
  {
     pager_printf(ch, "Sorry. You have requested more than %d display " 
                      "lines.\n", MAX_DISPLAY_LINES);
     return;
  }

  argstr = one_argument (argstr, arg1);
  while ( !arg1.empty() )                      /* build the operand table        */
  {
     if ( op_num >= MAX_NUM_OPS )
     {
        pager_printf(ch, "Sorry. You have entered more than %d operands.\n",
           MAX_NUM_OPS );
        return;
     }
     if ( !go_parse_operand (ch, arg1, &op_num, &sor_ind, &sor_dir,
        &or_sw, &np_sw, &nm_sw, &ng_sw, &do_sw, &d2_sw ) )
        return;
     argstr = one_argument (argstr, arg1);
  }
  if (op_num <= 0)
  {
     pager_printf(ch, "Sorry. You did not include any valid operands.\n");
     return;
  }
  if ( do_sw ) 
    display_operand_table (ch, op_num);
  if ( !go_read(ch, dis_num, op_num, sor_ind,          /* future expansion*/
        sor_dir, or_sw, np_sw, nm_sw, ng_sw, d2_sw) )
     return;
}

char *gr_strc (char c)           /* convert a char to a str */
{
  static char s[2] = "s";
  s[0]=c;
  return s;
}

struct GrubPlayerEntry
{
   GR_STRUCT rec;
   int full_level;
   int full_room;
   char clan_abbrev[4];
};

static char gr_class_char( size_t cls_idx )
{
   static constexpr char kClassChars[] = "CPEBSDLFM";
   static_assert( sizeof(kClassChars) - 1 == MAX_ABILITY, "kClassChars must match MAX_ABILITY" );
   return ( cls_idx < MAX_ABILITY ) ? kClassChars[cls_idx] : '?';
}

static const char *gr_race_abbrev( size_t race_idx )
{
   static constexpr const char *kRaceAbbrev[MAX_RACE] = {
      "Hu", "Wo", "Tw", "Ro", "Ht", "MC", "Sh", "Ga", "Ja", "Ad",
      "Ew", "Ve", "De", "Tr", "CF", "Qu", "Su", "Fa", "It", "Dv",
      "Go", "Dr", "Fi", "Ba", "Bo", "To", "Du", "Ku", "Se", "Gr",
      "Ye", "Gn", "Ds", "Co", "PD", "AD", "GD", "As", "ID", "Gd",
      "No"
   };
   static_assert( sizeof(kRaceAbbrev) / sizeof(kRaceAbbrev[0]) == MAX_RACE,
                  "kRaceAbbrev must match MAX_RACE" );
   return ( race_idx < MAX_RACE ) ? kRaceAbbrev[race_idx] : "??";
}

static void gr_format_clan_abbrev( const char *name, char out[4] )
{
   if ( !name || name[0] == '\0' )
   {
      memcpy( out, "   ", 4 );
      return;
   }
   size_t i = 0;
   while ( i < 3 && name[i] != '\0' )
   {
      out[i] = name[i];
      ++i;
   }
   while ( i < 3 )
      out[i++] = ' ';
   out[3] = '\0';
}

static int gr_clan_find_index( const std::string &clan_name )
{
   if ( clan_name.empty() )
      return 0;

   GameContext *ctx = GameContext::current();
   int idx = 1;
   for ( CLAN_DATA *c = ctx->first_clan; c; c = c->next, ++idx )
   {
      if ( c->name && !str_cmp( c->name, clan_name.c_str() ) )
         return idx;
   }
   idx = 1;
   for ( CLAN_DATA *c = ctx->first_clan; c; c = c->next, ++idx )
   {
      if ( c->name && !str_prefix( clan_name.c_str(), c->name ) )
         return idx;
   }
   return 0;
}

static void gr_clan_abbrev_by_index( size_t clan_idx, char out[4] )
{
   if ( clan_idx == 0 )
   {
      memcpy( out, "   ", 4 );
      return;
   }
   size_t idx = 1;
   for ( CLAN_DATA *c = GameContext::current()->first_clan; c; c = c->next, ++idx )
   {
      if ( idx == clan_idx )
      {
         gr_format_clan_abbrev( c->name, out );
         return;
      }
   }
   memcpy( out, "???", 4 );
}

static const char *gr_council_abbrev( size_t coun_idx )
{
   return ( coun_idx == 0 ) ? "   " : "???";
}

static void gr_trim_right( std::string &s )
{
   while ( !s.empty() && ( s.back() == '\r' || s.back() == '\n' || s.back() == ' ' || s.back() == '\t' ) )
      s.pop_back();
}

static void gr_copy_cstr( char *dst, size_t dst_size, const std::string &src )
{
   if ( dst_size == 0 )
      return;
   size_t len = std::min( src.size(), dst_size - 1 );
   if ( len > 0 )
      memcpy( dst, src.data(), len );
   dst[len] = '\0';
}

static bool gr_is_tilde_key( const std::string &key )
{
   return !str_cmp( key, "Name" ) || !str_cmp( key, "ShortDescr" )
       || !str_cmp( key, "LongDescr" ) || !str_cmp( key, "Description" )
       || !str_cmp( key, "Password" ) || !str_cmp( key, "Bamfin" )
       || !str_cmp( key, "Email" ) || !str_cmp( key, "Bamfout" )
       || !str_cmp( key, "Rank" ) || !str_cmp( key, "Bestowments" )
       || !str_cmp( key, "Title" ) || !str_cmp( key, "Homepage" )
       || !str_cmp( key, "Bio" ) || !str_cmp( key, "AuthedBy" )
       || !str_cmp( key, "Prompt" ) || !str_cmp( key, "Clan" )
       || !str_cmp( key, "Targ" ) || !str_cmp( key, "Helled" );
}

static bool gr_parse_pfile( const std::string &filepath, const std::string &fallback_name, GrubPlayerEntry &entry )
{
   std::ifstream fp( filepath );
   if ( !fp.is_open() )
      return false;

   std::string line;
   bool saw_header = false;
   while ( std::getline( fp, line ) )
   {
      gr_trim_right( line );
      if ( line.empty() )
         continue;
      saw_header = ( line == "#PLAYER" );
      break;
   }
   if ( !saw_header )
      return false;

   memset( &entry, 0, sizeof(entry) );
   gr_copy_cstr( entry.rec.name, sizeof(entry.rec.name), fallback_name );
   entry.rec.pkill = 'N';
   memcpy( entry.clan_abbrev, "   ", 4 );

   while ( std::getline( fp, line ) )
   {
      gr_trim_right( line );
      size_t start = line.find_first_not_of( " \t" );
      if ( start == std::string::npos )
         continue;
      if ( line[start] == '*' )
         continue;

      size_t sep = line.find_first_of( " \t", start );
      std::string key = ( sep == std::string::npos ) ? line.substr( start ) : line.substr( start, sep - start );
      if ( key == "End" || key == "#OBJECT" || key == "#END" )
         break;

      std::string rest;
      if ( sep != std::string::npos )
      {
         size_t val_start = line.find_first_not_of( " \t", sep );
         if ( val_start != std::string::npos )
            rest = line.substr( val_start );
      }

      if ( gr_is_tilde_key( key ) )
      {
         std::string extra;
         while ( rest.find( '~' ) == std::string::npos && std::getline( fp, extra ) )
            rest += extra;
         size_t tilde = rest.find( '~' );
         if ( tilde != std::string::npos )
            rest.resize( tilde );
      }
      else if ( !str_cmp( key, "Alias" ) )
      {
         std::string extra;
         while ( std::count( rest.begin(), rest.end(), '~' ) < 2 && std::getline( fp, extra ) )
            rest += extra;
      }

      if ( !str_cmp( key, "Name" ) )
      {
         gr_copy_cstr( entry.rec.name, sizeof(entry.rec.name), rest );
      }
      else if ( !str_cmp( key, "Sex" ) )
      {
         int v = atoi( rest.c_str() );
         entry.rec.sex = static_cast<char>( URANGE( 0, v, 2 ) );
      }
      else if ( !str_cmp( key, "Race" ) )
      {
         int v = atoi( rest.c_str() );
         entry.rec.race = static_cast<char>( URANGE( 0, v, MAX_RACE - 1 ) );
      }
      else if ( !str_cmp( key, "MainAbility" ) )
      {
         int v = atoi( rest.c_str() );
         entry.rec.plrclass = static_cast<char>( URANGE( 0, v, MAX_ABILITY - 1 ) );
      }
      else if ( !str_cmp( key, "Toplevel" ) )
      {
         int v = atoi( rest.c_str() );
         entry.full_level = v;
         entry.rec.level = static_cast<char>( URANGE( 0, v, 255 ) );
      }
      else if ( !str_cmp( key, "Room" ) )
      {
         int v = atoi( rest.c_str() );
         entry.full_room = v;
         entry.rec.room = static_cast<short>( URANGE( -32768, v, 32767 ) );
      }
      else if ( !str_cmp( key, "Gold" ) )
      {
         entry.rec.gold = strtol( rest.c_str(), nullptr, 10 );
      }
      else if ( !str_cmp( key, "Clan" ) )
      {
         int clan_idx = gr_clan_find_index( rest );
         entry.rec.clan = static_cast<char>( URANGE( 0, clan_idx, 127 ) );
         gr_format_clan_abbrev( rest.c_str(), entry.clan_abbrev );
      }
      else if ( !str_cmp( key, "Site" ) )
      {
         std::istringstream iss( rest );
         std::string site_tok;
         iss >> site_tok;
         gr_copy_cstr( entry.rec.site, sizeof(entry.rec.site), site_tok );
      }
      else if ( !str_cmp( key, "Lastplayed" ) )
      {
         entry.rec.last = strtol( rest.c_str(), nullptr, 10 );
      }
      else if ( !str_cmp( key, "PKills" ) )
      {
         if ( atoi( rest.c_str() ) > 0 )
            entry.rec.pkill = 'Y';
      }
   }

   return true;
}

static std::vector<GrubPlayerEntry> gr_scan_pfiles( void )
{
   std::vector<GrubPlayerEntry> entries;

   for ( char letter = 'a'; letter <= 'z'; ++letter )
   {
      std::string dir_path = str_printf( "%s%c", PLAYER_DIR, letter );
      DIR *dp = opendir( dir_path.c_str() );
      if ( !dp )
         continue;

      std::vector<std::string> names;
      while ( struct dirent *de = readdir( dp ) )
      {
         const char *fname = de->d_name;
         if ( !fname || fname[0] == '.' || strchr( fname, '.' ) != nullptr )
            continue;
         std::string full_path = dir_path + "/" + fname;
         struct stat st;
         if ( stat( full_path.c_str(), &st ) == 0 && S_ISREG( st.st_mode ) )
            names.emplace_back( fname );
      }
      closedir( dp );

      std::sort( names.begin(), names.end() );
      for ( const std::string &fname : names )
      {
         GrubPlayerEntry entry;
         if ( gr_parse_pfile( dir_path + "/" + fname, fname, entry ) )
            entries.push_back( entry );
      }
   }

   return entries;
}

/*
 * Evaluate one operand against a player entry
 */
static bool gr_eval_field( const GrubPlayerEntry &e, int cou )
{
   switch ( gr_op[cou].field )
   {
   case name:     return go_eval_str( e.rec.name, gr_op[cou].op, gr_op[cou].sval );
   case sex:      return go_eval_num( static_cast<unsigned char>( e.rec.sex ), gr_op[cou].op, gr_op[cou].nval );
   case plrclass: return go_eval_num( static_cast<unsigned char>( e.rec.plrclass ), gr_op[cou].op, gr_op[cou].nval );
   case race:     return go_eval_num( static_cast<unsigned char>( e.rec.race ), gr_op[cou].op, gr_op[cou].nval );
   case level:    return go_eval_num( e.full_level, gr_op[cou].op, gr_op[cou].nval );
   case room:     return go_eval_num( e.full_room, gr_op[cou].op, gr_op[cou].nval );
   case gold:     return go_eval_num( e.rec.gold, gr_op[cou].op, gr_op[cou].nval );
   case clan:     return go_eval_num( static_cast<unsigned char>( e.rec.clan ), gr_op[cou].op, gr_op[cou].nval );
   case council:  return go_eval_num( static_cast<unsigned char>( e.rec.council ), gr_op[cou].op, gr_op[cou].nval );
   case site:     return go_eval_str( e.rec.site, gr_op[cou].op, gr_op[cou].sval );
   case last:     return go_eval_num( e.rec.last, gr_op[cou].op, gr_op[cou].nval );
   case pkill:    return go_eval_str( gr_strc( e.rec.pkill ), gr_op[cou].op, gr_op[cou].sval );
   default:       return FALSE;
   }
}

/*
 * Evaluate one input record to see if it matches all search criteria
 */
bool gr_eval_and ( const GrubPlayerEntry &e, int op_num )
{
   for ( int cou = 0; cou < op_num; cou++ )
   {
      if ( !gr_eval_field( e, cou ) )
         return FALSE;
   }
   return TRUE;
}

/*
 * Evaluate one input record to see if it matches any search criteria
 */
bool gr_eval_or ( const GrubPlayerEntry &e, int op_num )
{
   for ( int cou = 0; cou < op_num; cou++ )
   {
      if ( gr_eval_field( e, cou ) )
         return TRUE;
   }
   return FALSE;
}

void gr_init (void)
{
  SPRINTF(gr_fd[ 0].nam, "name"   ); gr_fd[0].num=FALSE;
  SPRINTF(gr_fd[ 1].nam, "sex"    ); gr_fd[ 1].num=TRUE;
  SPRINTF(gr_fd[ 2].nam, "class"  ); gr_fd[ 2].num=TRUE;
  SPRINTF(gr_fd[ 3].nam, "race"   ); gr_fd[ 3].num=TRUE;
  SPRINTF(gr_fd[ 4].nam, "level"  ); gr_fd[ 4].num=TRUE;
  SPRINTF(gr_fd[ 5].nam, "room"   ); gr_fd[ 5].num=TRUE;
  SPRINTF(gr_fd[ 6].nam, "gold"   ); gr_fd[ 6].num=TRUE;
  SPRINTF(gr_fd[ 7].nam, "clan"   ); gr_fd[ 7].num=TRUE;
  SPRINTF(gr_fd[ 8].nam, "council"); gr_fd[ 8].num=TRUE;
  SPRINTF(gr_fd[ 9].nam, "site"   ); gr_fd[ 9].num=FALSE;
  SPRINTF(gr_fd[10].nam, "last"   ); gr_fd[10].num=TRUE;
  SPRINTF(gr_fd[11].nam, "pkill"  ); gr_fd[11].num=FALSE;
}

/*
 *  Store operand's operator and value in operand table.
 */
bool gr_parse_operator( CHAR_DATA *ch, const std::string &pch_in, int *op_num )
{
    enum op_type { EQ, NE, SU, GE, GT, LE, LT };
    int cou;
    std::string pch = pch_in;
    const char *opstr[7] = { "=", "!=", "<>", ">=", ">", "<=", "<" };

    if ( !op_num || *op_num < 0 || *op_num >= MAX_NUM_OPS )
    {
        ch_printf( ch, "Sorry. You have entered more than %d operands.\n", MAX_NUM_OPS );
        return FALSE;
    }

    gr_op[*op_num].op = -1;
    for ( cou = 0; cou < 7; cou++ )
        if ( !str_prefix( opstr[cou], pch.c_str() ) )
        {
            gr_op[*op_num].op = cou;
            break;
        }

    if ( gr_op[*op_num].op < 0 )
    {
        ch_printf( ch, "Invalid operator: %s\n", pch.c_str() );
        return FALSE;
    }

    if ( gr_op[*op_num].op == EQ || gr_op[*op_num].op == LT
    ||   gr_op[*op_num].op == GT )
        pch = pch.substr( 1 );
    else
        pch = pch.substr( 2 );   /* advance to operand value */

    if ( pch.empty() )
    {
        ch_printf( ch, "Value is missing from operand.\n" );
        return FALSE;
    }

    if ( gr_fd[gr_op[*op_num].field].num )
    {
        gr_op[*op_num].num = TRUE;
        const bool is_num = isdigit( static_cast<unsigned char>( pch[0] ) )
            || ( ( pch[0] == '-' || pch[0] == '+' ) && pch.size() > 1
                 && isdigit( static_cast<unsigned char>( pch[1] ) ) );
        if ( is_num )
        {
            gr_op[*op_num].nval = strtoi( pch );
        }
        else if ( gr_op[*op_num].field == plrclass )
        {
            int matched = -1;
            for ( int i = 0; i < MAX_ABILITY; ++i )
            {
                if ( ability_name[i] && !str_prefix( pch.c_str(), ability_name[i] ) )
                {
                    matched = i;
                    break;
                }
            }
            if ( matched < 0 )
            {
                ch_printf( ch, "Invalid class value: %s\n", pch.c_str() );
                return FALSE;
            }
            gr_op[*op_num].nval = matched;
        }
        else if ( gr_op[*op_num].field == race )
        {
            int matched = -1;
            for ( int i = 0; i < MAX_RACE; ++i )
            {
                if ( race_table[i].race_name[0] != '\0' && !str_prefix( pch.c_str(), race_table[i].race_name ) )
                {
                    matched = i;
                    break;
                }
            }
            if ( matched < 0 )
            {
                ch_printf( ch, "Invalid race value: %s\n", pch.c_str() );
                return FALSE;
            }
            gr_op[*op_num].nval = matched;
        }
        else if ( gr_op[*op_num].field == clan )
        {
            if ( !str_cmp( pch.c_str(), "none" ) )
            {
                gr_op[*op_num].nval = 0;
            }
            else
            {
                int matched = gr_clan_find_index( pch );
                if ( matched <= 0 )
                {
                    ch_printf( ch, "Invalid clan value: %s\n", pch.c_str() );
                    return FALSE;
                }
                gr_op[*op_num].nval = matched;
            }
        }
        else
        {
            gr_op[*op_num].nval = strtoi( pch );   /* store num operand value in table */
        }
    }
    else
    {
        if ( pch.size() >= MAX_FIELD_LENGTH )
        {
            ch_printf( ch, "Char string is too long:%s\n", pch.c_str() );
            return FALSE;
        }
        gr_op[*op_num].num = FALSE;
        SPRINTF( gr_op[*op_num].sval, "%s", pch.c_str() );  /* store str operand value in table */
    }

    (*op_num)++;                         /* operand now stored in table      */
    return TRUE;
}

/*
 * Store operand's field name in the operand table.
 */
bool gr_parse_operand( CHAR_DATA *ch, const std::string &arg_in, bool *or_sw, int *op_num )
{
    std::string arg = arg_in;

    if ( arg == "or" )
        return *or_sw = TRUE;

    for ( int cou = 1; cou <= GR_NUM_FIELDS; cou++ )   /* check field name */
    {
        if ( !str_prefix( gr_fd[cou - 1].nam, arg.c_str() ) )
        {
            if ( !op_num || *op_num < 0 || *op_num >= MAX_NUM_OPS )
            {
                ch_printf( ch, "Sorry. You have entered more than %d operands.\n", MAX_NUM_OPS );
                return FALSE;
            }
            std::string rest = arg.substr( strlen( gr_fd[cou - 1].nam ) );
            gr_op[*op_num].field = cou - 1;            /* store field name */

            if ( !gr_parse_operator( ch, rest, op_num ) )
                return FALSE;

            return TRUE;
        }
    }

    ch_printf( ch, "Sorry. Invalid field name: %s\n", arg.c_str() );
    return FALSE;
}

static void gr_emit_entry( CHAR_DATA *ch, const GrubPlayerEntry &e, int op_num,
                           bool or_sw, int dis_num, bool &title_sw, int &tot_match )
{
   static constexpr char kSexChars[] = "NMF";
   bool res = or_sw ? gr_eval_or( e, op_num ) : gr_eval_and( e, op_num );
   if ( !res )
      return;

   tot_match++;
   if ( !title_sw && dis_num > 0 )
   {
      ch_printf( ch,
         "\n%-12s %-2s %1s %-2s %1s %3s %3s %5s %11s %-15s %-6s %s\n",
         "Name", "Lv", "S", "R", "C", "Cln", "Cou", "Room", "Gold",
         "Site", "Last", "Pk" );
      title_sw = TRUE;
   }
   if ( tot_match <= dis_num )
   {
      size_t sex_idx  = static_cast<unsigned char>( e.rec.sex );
      size_t race_idx = static_cast<unsigned char>( e.rec.race );
      size_t cls_idx  = static_cast<unsigned char>( e.rec.plrclass );
      size_t coun_idx = static_cast<unsigned char>( e.rec.council );

      char sex_ch = ( sex_idx < sizeof(kSexChars) - 1 ) ? kSexChars[sex_idx] : '?';
      char cls_ch = gr_class_char( cls_idx );
      const char *race_str = gr_race_abbrev( race_idx );
      const char *coun_str = gr_council_abbrev( coun_idx );
      char pkill_ch = isprint( static_cast<unsigned char>( e.rec.pkill ) ) ? e.rec.pkill : '?';

      ch_printf( ch,
         "%-12s %2d %c %2s %c %3s %3s %5d %11ld %-15s %6ld %c\n",
         e.rec.name, e.full_level, sex_ch,
         race_str, cls_ch, e.clan_abbrev, coun_str,
         e.full_room, e.rec.gold, e.rec.site, e.rec.last, pkill_ch );
   }
}

static void gr_rebuild( CHAR_DATA *ch )
{
   std::vector<GrubPlayerEntry> entries = gr_scan_pfiles();
   const char *tmp_path = SYSTEM_DIR "grub.dat.tmp";
   const char *dst_path = SYSTEM_DIR "grub.dat";

   FILE *fp = fopen( tmp_path, "wb" );
   if ( !fp )
   {
      ch_printf( ch, "Unable to open %s for writing.\n", tmp_path );
      return;
   }

   for ( const GrubPlayerEntry &e : entries )
   {
      if ( fwrite( &e.rec, sizeof(e.rec), 1, fp ) != 1 )
      {
         FCLOSE( fp );
         remove( tmp_path );
         ch_printf( ch, "Error writing %s.\n", tmp_path );
         return;
      }
   }

   FCLOSE( fp );
   if ( rename( tmp_path, dst_path ) != 0 )
   {
      remove( tmp_path );
      ch_printf( ch, "Error replacing %s.\n", dst_path );
      return;
   }

   ch_printf( ch, "Rebuilt %s with %zu player record(s).\n", dst_path, entries.size() );
}

/*
 * Read the input file (or scan live pfiles when grub.dat is absent)
 * to select records matching the search criteria
 */
void gr_read (
     CHAR_DATA *ch, int op_num, bool or_sw, int dis_num)
{
  FILE *fp;
  bool title_sw = FALSE;                    /* only print title once     */
  int  tot_match = 0;                       /* total records matched     */
  GR_STRUCT r;                              /* input (physical record)   */

  if ( ( fp = fopen( SYSTEM_DIR "grub.dat", "rb" ) ) != NULL )
  {
     while ( fread( &r, sizeof(r), 1, fp ) == 1 ) /* read each input record */
     {
        r.name[MAX_NAME_LENGTH - 1] = '\0';
        r.site[MAX_SITE_LENGTH - 1] = '\0';
        GrubPlayerEntry entry;
        entry.rec = r;
        entry.full_level = static_cast<unsigned char>( r.level );
        entry.full_room = r.room;
        gr_clan_abbrev_by_index( static_cast<unsigned char>( r.clan ), entry.clan_abbrev );
        gr_emit_entry( ch, entry, op_num, or_sw, dis_num, title_sw, tot_match );
     }
     FCLOSE (fp);
  }
  else
  {
     std::vector<GrubPlayerEntry> entries = gr_scan_pfiles();
     for ( const GrubPlayerEntry &entry : entries )
        gr_emit_entry( ch, entry, op_num, or_sw, dis_num, title_sw, tot_match );
  }

  if (tot_match == 0 )
     ch_printf(ch, "Zero matches were found.\n");
  else ch_printf(ch, "%5d matches in total\n", tot_match);
}

/*
 * GRUB (Gorog's Revenge on Unruly Bastards)
 *
 * This command is used by mud administrators to obtain info from the
 * player files - often to deal with unruly problem players.
 *
 * It works in two phases. The first phase processes the command line
 * entered by the user and stores each operand in an operand table.
 * Each entry in this table contains the field to be compared, the
 * the operation to be performed and the value to be compared to the
 * record's value.
 *
 * The second phase reads each input record - one record for each player.
 * It then compares the appropriate values from the input record to
 * each operand in the operand table.
 */
void do_grub (CHAR_DATA *ch, char *argument)
{
  std::string arg1;
  std::string argstr = argument;
  bool or_sw = FALSE;                       /* or search criteria           */
  int  dis_num;                             /* display lines requested      */
  int  op_num = 0;                          /* num of operands on cmd line  */

  memset(gr_op, 0, sizeof(gr_op));
  gr_init();				    /* initialize data structures   */
  argstr = one_argument (argstr, arg1);
  if ( arg1.empty() )
  {
     ch_printf(ch, "Syntax <max results> [keywords] [operands].\n");
     ch_printf(ch, "       grub rebuild\n");
     return;
  }
  if ( !str_cmp( arg1, "rebuild" ) )
  {
     gr_rebuild( ch );
     return;
  }
  if ( isdigit(static_cast<unsigned char>(*arg1.c_str())) )        /* first argument is number of display lines */
     dis_num = strtoi( arg1 );
  else
  {
     ch_printf(ch, "You did not specify the number of display lines.\n");
     return;
  }

  argstr = one_argument (argstr, arg1);
  while ( !arg1.empty() )
  {					        /* build the operand table */
     if ( op_num >= MAX_NUM_OPS )
     {
        ch_printf(ch, "Sorry. You have entered more than %d operands.\n",
           MAX_NUM_OPS);
        return;
     }
     if ( !gr_parse_operand (ch, arg1, &or_sw, &op_num) )
        return;
     argstr = one_argument (argstr, arg1);
  }
  /*display_operand_table (op_num);*/
  gr_read( ch, op_num, or_sw, dis_num );      /* read the input file     */
}


/*
 * The "showlayers" command is used to list all layerable eq in the
 * mud so that we can keep track of it. It lists one line for each
 * piece of unique eq. If there are 1,000 shrouds in the game, it
 * doesn't list 1,000 lines for each shroud - just one line for the shroud.
 */

void do_showlayers( CHAR_DATA *ch, char *argument )
{
OBJ_INDEX_DATA *pObj;
std::string arg1;
std::string argstr = argument;

int hash;                                           /* hash counter */
int cou = 0;                                        /* display counter */
int display_limit;                                  /* display limit */

argstr = one_argument (argstr, arg1);

if ( arg1.empty() )
{
send_to_char( "Syntax:\n", ch);
send_to_char( "showlayers n  -  display maximum of n lines.\n", ch);
return;
}

display_limit = strtoi(arg1);
pager_printf(ch, "      Vnum      Wear Layer   Description \n");
GameContext *ctx = resolve_game_context(ch->game);
for (hash = 0; hash < MAX_KEY_HASH; hash++) /* loop thru obj_index_hash */
  if ( ctx->obj_index_hash[hash] )
     for (pObj=ctx->obj_index_hash[hash]; pObj; pObj=pObj->next)
         if (pObj->layers > 0)
         {
            if (++cou <= display_limit)
            pager_printf(ch, "%4d&R&w %5d&R&w %5d&R&w %s&R&w   %s&R&w\n",
              cou, pObj->vnum, pObj->layers, bitset_to_string(pObj->wear_flags, w_flags).c_str(), 
              pObj->short_descr);
          }
}

/*
 * Sorts the arrays "vnums" and "count" based on the order in "count"
 */
void zero_sort( int *vnums, int *count, int left, int right )
{
int i=left, j=right, swap, test;
if ( left < 0 || left >= right ) return;
test = count[(left + right) / 2];
do {
   while (count[i] > test) i++;
   while (test > count[j]) j--;
   if (i <= j) {
      swap=count[i]; count[i] = count[j]; count[j] = swap;
      swap=vnums[i]; vnums[i] = vnums[j]; vnums[j] = swap;
      i++; j--;
      }
   }
while (i <= j);
if (left < j)  zero_sort (vnums, count, left, j);
if (i < right) zero_sort (vnums, count, i, right);
}

void diag_visit_obj( CHAR_DATA *ch, OBJ_DATA *obj )
{
   if ( !obj )
      return;
   pager_printf(ch, "***obj=%s\n", obj->name ? obj->name : "(null)" );
   if ( obj->first_content )
   {
      diag_visit_obj( ch, obj->first_content );
      if ( obj->next_content )
         diag_visit_obj( ch, obj->next_content );
   }
   else
   if ( obj->next_content )
      diag_visit_obj( ch, obj->next_content );
   else
   return;
}

/*
 * Sort function used by diagnose "rf" to sort integers
 */

int diag_int_comp(const void *i, const void *j)
{
return *(int*)i - *(int*)j;
}

/*
 * Displays the help screen for the "diagnose" command
 */
void diagnose_help (CHAR_DATA *ch)
{
send_to_char( "Syntax:\n", ch);
send_to_char( "diagnose of n  -  object frequency top n objects\n", ch );
send_to_char( "diagnose zero  -  count objects with zero weight\n", ch );
send_to_char( "diagnose zero n - list n objects with zero weight\n", ch );
send_to_char( "diagnose rf n lo hi - room flag search.\n"
   "   list room vnums between lo and hi that match n.\n", ch );
send_to_char( "   e.g. diagnose rf 6 901 969 - list all rooms in Olympus\n"
   "      that are nomob and deathtraps.\n", ch );
send_to_char( "   e.g. diagnose rf 2 - list all deathtraps.\n", ch );
send_to_char( "diagnose mrc num racevnum1 vnum2 - mobs/race/class\n"
   "   display all mobs of a particular race/class combo.\n"
   "   e.g. diagnose mrc 50 0 3 7500 7534 - show 50 human warriors "
   " in Edo.\n", ch);
send_to_char( "diagnose time  -  display current server month/day/hour/min\n", ch );
send_to_char( "diagnose visit -  inspect carried object hierarchy\n", ch );

}

/*
 * Takes an object vnum and the count of the number of times
 * that object occurs and decides whether or not to include it in the
 * frequency table which contains the "top n" frequently occurring objects.
 */

void diag_ins (OBJ_INDEX_DATA *p, int siz, OBJ_INDEX_DATA **f, CHAR_DATA *ch)
{
    (void)ch;
int  cou =  0;                             /* temporary counter */
int  ins = -1;                             /* insert pos in dynamic f array */

if (!f[siz-1] || p->count>f[siz-1]->count) /* don't bother looping thru f */
   while ( cou<siz && ins<0 )              /* should this vnum be insertted? */
      if ( !f[cou++] || p->count > f[cou-1]->count )
         ins = cou-1;                      /* needs to go into pos "cou" */

if ( ins>=0 )                              /* if vnum occurs more frequently */
   {
   for (cou = siz-1; cou > ins; cou--)     /* open a slot in the table */
       f[cou] = f[cou-1];
   f[ins] = p;                             /* insert pointer in empty slot */
   }
}

/*
 * The "diagnose" command is designed to be expandable and take different
 * parameters to handle different diagnostic routines.
 */

void do_diagnose( CHAR_DATA *ch, char *argument )
{
#define   DIAG_MAX_SIZE  1000
OBJ_INDEX_DATA *pObj;
OBJ_INDEX_DATA **freq;                        /* dynamic array of pointers */
std::string arg1;
std::string arg2;
std::string arg3;
std::string arg4;
std::string arg5;
std::string arg6;
std::string argstr = argument;
int   num = 20;                               /* display lines requested */
int   cou;

argstr = one_argument( argstr, arg1 );
argstr = one_argument( argstr, arg2 );
argstr = one_argument( argstr, arg3 );
argstr = one_argument( argstr, arg4 );
argstr = one_argument( argstr, arg5 );
argstr = one_argument( argstr, arg6 );

if (arg1.empty()) {                                 /* empty arg gets help screen */
   diagnose_help(ch);
   return;
   }

if ( !str_cmp(arg1, "time") )
{
struct tm *t = localtime(&current_time);

if ( !t )
   return;

pager_printf( ch, "mon=%d day=%d hh=%d mm=%d\n", 
   t->tm_mon+1, t->tm_mday, t->tm_hour, t->tm_min);
return;
}

if (!str_cmp(arg1, "rf"))
{
   #define DIAG_RF_MAX_SIZE 5000
   ROOM_INDEX_DATA *pRoom;
   int match, lo, hi, hit_cou, vnum[DIAG_RF_MAX_SIZE];

   if (arg2.empty())                                   /* empty arg gets help scrn */
   {
      diagnose_help(ch);
      return;
   }
   else match = strtoi (arg2);

   hit_cou = 0;                                 /* number of vnums found */
   lo = (!arg3.empty()) ? strtoi (arg3) : 0;
   hi = (!arg4.empty()) ? strtoi (arg4) : 32767;

   ch_printf (ch, "\nRoom Vnums\n");
   GameContext *ctx = resolve_game_context(ch->game);
   for (cou = 0; cou < MAX_KEY_HASH; cou++)
   {
      if ( ctx->room_index_hash[cou] )
         for (pRoom = ctx->room_index_hash[cou]; pRoom; pRoom = pRoom->next)
         {
            if (pRoom->vnum >= lo && pRoom->vnum <= hi)
            {
               if (BV_IS_SET(pRoom->room_flags,match)
               && hit_cou < DIAG_RF_MAX_SIZE)
	               vnum[hit_cou++] = pRoom->vnum;
            }
         }
   }
   qsort(vnum, hit_cou, sizeof(int), diag_int_comp);      /* sort vnums    */
   for (cou=0; cou<hit_cou; cou++)
       ch_printf (ch, "%5d %6d\n", cou+1, vnum[cou]);   /* display vnums */
   return;
}

if (!str_cmp(arg1, "of")) {
   if (!arg2.empty())                                    /* empty arg gets dft number */
      num = strtoi (arg2);
   if (num > DIAG_MAX_SIZE  || num < 1) {        /* display num out of bounds */
      diagnose_help(ch);
      return;
      }
   CREATE_ARRAY(freq, OBJ_INDEX_DATA *, num);           /* dynamic freq array */
   for (cou = 0; cou < num; cou++)                /* initialize freq array */
       freq[cou] = NULL;                          /* to NULL pointers */
   GameContext *ctx = resolve_game_context(ch->game);
   for (cou = 0; cou < MAX_KEY_HASH; cou++) {     /* loop thru obj_index_hash */
       if ( ctx->obj_index_hash[cou] )                 /* safety check */
          for (pObj=ctx->obj_index_hash[cou];          /* loop thru all pObjInd */
               pObj; pObj=pObj->next)
               diag_ins (pObj, num, freq, ch);    /* insert pointer into list */
       }
   ch_printf (ch, "\nObject Frequencies\n");  /* send results to char */
   for (cou = 0; cou < num && freq[cou]; cou++)
       ch_printf(ch, "%3d%8d%8d\n", cou+1,freq[cou]->vnum,freq[cou]->count);
   DISPOSE_ARRAY(freq);
   return;
   }

if (!str_cmp(arg1, "zero"))
{
   #define ZERO_MAX   1500
   int vnums[ZERO_MAX];
   int count[ZERO_MAX];
   int zero_obj_ind = 0;                        /* num of obj_ind's with 0 wt */
   int zero_obj     = 0;                        /* num of objs with 0 wt */
   int zero_num     = -1;                       /* num of lines requested */

   if (!arg2.empty())
      zero_num = strtoi (arg2);
   GameContext *ctx = resolve_game_context(ch->game);
   for (cou = 0; cou < MAX_KEY_HASH; cou++)     /* loop thru obj_index_hash */
       if ( ctx->obj_index_hash[cou] )
          for (pObj=ctx->obj_index_hash[cou]; pObj; pObj=pObj->next)
              if (pObj->weight == 0) {
                 zero_obj_ind++;
                 zero_obj += pObj->count;
                 if (zero_obj_ind <= ZERO_MAX) {
                    vnums[zero_obj_ind - 1] = pObj->vnum;
                    count[zero_obj_ind - 1] = pObj->count;
                    }
                 }
   int sort_cou = UMIN (zero_obj_ind, ZERO_MAX);
   if (zero_num > 0 && sort_cou > 0) {
      zero_sort (vnums, count, 0, sort_cou - 1);
      zero_num = UMIN (zero_num, sort_cou);
      for (cou=0; cou<zero_num; cou++)
          ch_printf (ch, "%6d %6d %6d\n",
                     cou+1, vnums[cou], count[cou]);
      }
   ch_printf (ch, "%6d %6d\n", zero_obj_ind, zero_obj);
   return;
}

if (!str_cmp(arg1, "visit"))
{
diag_visit_obj( ch, ch->first_carrying);
return;
}

if (!str_cmp(arg1, "mrc"))
{
   MOB_INDEX_DATA *pm;
   sh_int race, dis_num, vnum1, vnum2, dis_cou = 0;

   if ( arg2.empty() || arg3.empty() || arg4.empty() || arg5.empty()
   ||  !isdigit(static_cast<unsigned char>(*arg2.c_str())) || !isdigit(static_cast<unsigned char>(*arg3.c_str())) || !isdigit(static_cast<unsigned char>(*arg4.c_str()))
   ||  !isdigit(static_cast<unsigned char>(*arg5.c_str())))
   {
      send_to_char( "Sorry. Invalid format.\n\n", ch);
      diagnose_help(ch);
      return;
   }
   dis_num  = UMIN(strtoi (arg2), DIAG_MAX_SIZE);
   race     = strtoi (arg3);
   vnum1    = strtoi (arg4);
   vnum2    = strtoi (arg5);

   send_to_char("\n", ch);

   GameContext *ctx = resolve_game_context(ch->game);
   for (cou = 0; cou < MAX_KEY_HASH; cou++)
   {
      if ( ctx->mob_index_hash[cou] )
         for (pm = ctx->mob_index_hash[cou]; pm; pm = pm->next)
         {
            if ( pm->vnum >= vnum1 && pm->vnum <= vnum2
            &&   pm->race==race && dis_cou++ < dis_num )
                pager_printf( ch, "%5d %s\n", pm->vnum, pm->player_name );
         }
   }
   return;
}

diagnose_help( ch );
}

