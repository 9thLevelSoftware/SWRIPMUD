/***************************************************************************
*                           STAR WARS REALITY 1.0                          *
*--------------------------------------------------------------------------*
* Star Wars Reality Code Additions and changes from the Smaug Code         *
* copyright (c) 1997 by Sean Cooper                                        *
* -------------------------------------------------------------------------*
* Starwars and Starwars Names copyright(c) Lucas Film Ltd.                 *
*--------------------------------------------------------------------------*
* SMAUG 1.0 (C) 1994, 1995, 1996 by Derek Snider                           *
* SMAUG code team: Thoric, Altrag, Blodkai, Narn, Haus,                    *
* Scryn, Rennard, Swordbearer, Gorog, Grishnakh and Tricops                *
* ------------------------------------------------------------------------ *
* Merc 2.1 Diku Mud improvments copyright (C) 1992, 1993 by Michael        *
* Chastain, Michael Quan, and Mitchell Tse.                                *
* Original Diku Mud copyright (C) 1990, 1991 by Sebastian Hammer,          *
* Michael Seifert, Hans Henrik St{rfeldt, Tom Madsen, and Katja Nyboe.     *
* ------------------------------------------------------------------------ *
*			 Online Reset Editing Module			   *
****************************************************************************/

/*
 * This file relies heavily on the fact that your linked lists are correct,
 * and that pArea->reset_first is the first reset in pArea.  Likewise,
 * pArea->reset_last *MUST* be the last reset in pArea.  Weird and
 * wonderful things will happen if any of your lists are messed up, none
 * of them good.  The most important are your pRoom->contents,
 * pRoom->people, rch->carrying, obj->contains, and pArea->reset_first ..
 * pArea->reset_last.  -- Altrag
 */
 
#if defined(macintosh)
#include <types.h>
#else
#include <sys/types.h>
#endif

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <vector>
#include "mud.h"

/* Externals */
extern	int	top_reset;
char *		sprint_reset	args( ( CHAR_DATA *ch, RESET_DATA *pReset,
					sh_int num, bool rlist ) );
RESET_DATA *	parse_reset	args( ( AREA_DATA *tarea, const std::string& argument,
					CHAR_DATA *ch ) );
int		get_wearloc	args( ( const std::string& type ) );
int		get_trapflag	args( ( const std::string& flag ) );
int		get_exflag	args( ( const std::string& flag ) );
size_t		get_rflag	args( ( const std::string& flag ) );
static int reset_get_rflag( const std::string& flag )
{
    size_t r = get_rflag(flag);
    return (r == (size_t)-1) ? -1 : static_cast<int>(r);
}
extern	const char *	const		ex_flags[];

static RESET_DATA *make_area_reset( AREA_DATA *area, char letter, int extra, int arg1, int arg2, int arg3 )
{
  RESET_DATA *reset = make_reset(letter, extra, arg1, arg2, arg3);
  reset->game = area->game;
  return reset;
}

static void free_reset( RESET_DATA *reset )
{
  DISPOSE(reset);
  --top_reset;
}

static void unlink_reset( AREA_DATA *area, RESET_DATA *reset )
{
  if ( area->last_mob_reset == reset )
    area->last_mob_reset = nullptr;
  if ( area->last_obj_reset == reset )
    area->last_obj_reset = nullptr;
  UNLINK(reset, area->first_reset, area->last_reset, next, prev);
  free_reset(reset);
}

static bool has_implicit_reset_dependents( const RESET_DATA *parent )
{
  const bool tracks_mobile = parent->command == 'M';
  bool tracks_object = true;
  for ( const RESET_DATA *next = parent->next; next; next = next->next )
  {
    const int bit_target = next->arg2 & BIT_RESET_TYPE_MASK;
    if ( next->command == 'M' )
      return false;
    if ( tracks_mobile && (next->command == 'G' || next->command == 'E'
    ||   (next->command == 'B' && bit_target == BIT_RESET_MOBILE)) )
      return true;
    if ( !tracks_object )
      continue;
    if ( next->command == 'O' || next->command == 'G' || next->command == 'E'
    ||   (next->command == 'P' && next->arg3 > 0) )
    {
      if ( !tracks_mobile )
        return false;
      tracks_object = false;
      continue;
    }

    if ( next->command == 'P' || (next->command == 'H' && next->arg1 <= 0)
    ||   (next->command == 'T' && IS_SET(next->extra, TRAP_OBJ) && next->arg3 <= 0)
    ||   (next->command == 'B' && bit_target == BIT_RESET_OBJECT && next->arg1 <= 0) )
      return true;
  }
  return false;
}

bool is_room_reset  args( ( RESET_DATA *pReset, ROOM_INDEX_DATA *aRoom,
                            AREA_DATA *pArea ) );
void add_obj_reset  args( ( AREA_DATA *pArea, char cm, OBJ_DATA *obj,
                            int v2, int v3 ) );
void delete_reset   args( ( AREA_DATA *pArea, RESET_DATA *pReset ) );
void instaroom      args( ( AREA_DATA *pArea, ROOM_INDEX_DATA *pRoom,
			    bool dodoors ) );
#define RID ROOM_INDEX_DATA
RID *find_room      args( ( CHAR_DATA *ch, const std::string& argument,
                            ROOM_INDEX_DATA *pRoom ) );
#undef RID
void edit_reset     args( ( CHAR_DATA *ch, const std::string& argumentin, AREA_DATA *pArea,
                            ROOM_INDEX_DATA *aRoom ) );
#define RD RESET_DATA
RD *find_reset      args( ( AREA_DATA *pArea, ROOM_INDEX_DATA *pRoom,
			    int num ) );
#undef RD
void list_resets    args( ( CHAR_DATA *ch, AREA_DATA *pArea,
			    ROOM_INDEX_DATA *pRoom, int start, int end ) );



RESET_DATA *find_reset(AREA_DATA *pArea, ROOM_INDEX_DATA *pRoom, int numb)
{
  RESET_DATA *pReset;
  int num = 0;
  
  for ( pReset = pArea->first_reset; pReset; pReset = pReset->next )
    if ( is_room_reset(pReset, pRoom, pArea) && ++num >= numb )
      return pReset;
  return NULL;
}

/* This is one loopy function.  Ugh. -- Altrag */
bool is_room_reset( RESET_DATA *pReset, ROOM_INDEX_DATA *aRoom,
                    AREA_DATA *pArea )
{
  ROOM_INDEX_DATA *pRoom;
  RESET_DATA *reset;
  int pr;
  
  if ( !aRoom )
    return TRUE;
  switch( pReset->command )
  {
  case 'M':
  case 'O':
    pRoom = get_room_index( pReset->arg3 );
    if ( !pRoom || pRoom != aRoom )
      return FALSE;
    return TRUE;
  case 'P':
  case 'T':
  case 'H':
    if ( pReset->command == 'H' )
      pr = pReset->arg1;
    else
      pr = pReset->arg3;
    for ( reset = pReset->prev; reset; reset = reset->prev )
      if ( (reset->command == 'O' || reset->command == 'P' ||
            reset->command == 'G' || reset->command == 'E') &&
           (!pr || pr == reset->arg1) && get_obj_index(reset->arg1) )
        break;
    if ( reset && is_room_reset(reset, aRoom, pArea) )
      return TRUE;
    return FALSE;
  case 'B':
    switch(pReset->arg2 & BIT_RESET_TYPE_MASK)
    {
      case BIT_RESET_DOOR:
      case BIT_RESET_ROOM:
        return (aRoom->vnum == pReset->arg1);
      case BIT_RESET_MOBILE:
        for ( reset = pReset->prev; reset; reset = reset->prev )
          if ( reset->command == 'M' && get_mob_index(reset->arg1) )
            break;
        if ( reset && is_room_reset(reset, aRoom, pArea) )
          return TRUE;
        return FALSE;
      case BIT_RESET_OBJECT:
        for ( reset = pReset->prev; reset; reset = reset->prev )
          if ( (reset->command == 'O' || reset->command == 'P' ||
                reset->command == 'G' || reset->command == 'E') &&
              (!pReset->arg1 || pReset->arg1 == reset->arg1) &&
                get_obj_index(reset->arg1) )
            break;
        if ( reset && is_room_reset(reset, aRoom, pArea) )
          return TRUE;
        return FALSE;
    }
    return FALSE;
  case 'G':
  case 'E':
    for ( reset = pReset->prev; reset; reset = reset->prev )
      if ( reset->command == 'M' && get_mob_index(reset->arg1) )
        break;
    if ( reset && is_room_reset(reset, aRoom, pArea) )
      return TRUE;
    return FALSE;
  case 'D':
  case 'R':
    pRoom = get_room_index( pReset->arg1 );
    if ( !pRoom || pRoom->area != pArea || (aRoom && pRoom != aRoom) )
      return FALSE;
    return TRUE;
  default:
    return FALSE;
  }
  return FALSE;
}

ROOM_INDEX_DATA *find_room( CHAR_DATA *ch, const std::string& argument,
                            ROOM_INDEX_DATA *pRoom )
{
  std::string arg;
  
  if ( pRoom )
    return pRoom;
  one_argument(argument, arg);
  if ( !is_number(arg) && arg[0] != '\0' )
  {
    send_to_char( "Reset to which room?\n", ch );
    return NULL;
  }
  if ( arg.empty() )
    pRoom = ch->in_room;
  else
    pRoom = get_room_index(strtoi(arg));
  if ( !pRoom )
  {
    send_to_char( "Room does not exist.\n", ch );
    return NULL;
  }
  return pRoom;
}

/* Separate function for recursive purposes */
#define DEL_RESET(area, reset, rprev) \
do { \
  rprev = reset->prev; \
  delete_reset(area, reset); \
  reset = rprev; \
  continue; \
} while(0)
void delete_reset( AREA_DATA *pArea, RESET_DATA *pReset )
{
  RESET_DATA *reset;
  RESET_DATA *reset_prev;

  if ( pReset->command == 'M' )
  {
    for ( reset = pReset->next; reset; reset = reset->next )
    {
      /* Break when a new mob found */
      if ( reset->command == 'M' )
        break;
      /* Delete anything mob is holding */
      if ( reset->command == 'G' || reset->command == 'E' )
        DEL_RESET(pArea, reset, reset_prev);
      if ( reset->command == 'B' &&
          (reset->arg2 & BIT_RESET_TYPE_MASK) == BIT_RESET_MOBILE &&
          (!reset->arg1 || reset->arg1 == pReset->arg1) )
        DEL_RESET(pArea, reset, reset_prev);
    }
  }
  else if ( pReset->command == 'O' || pReset->command == 'P' ||
            pReset->command == 'G' || pReset->command == 'E' )
  {
    for ( reset = pReset->next; reset; reset = reset->next )
    {
      if ( reset->command == 'T' &&
          (!reset->arg3 || reset->arg3 == pReset->arg1) )
        DEL_RESET(pArea, reset, reset_prev);
      if ( reset->command == 'H' &&
          (!reset->arg1 || reset->arg1 == pReset->arg1) )
        DEL_RESET(pArea, reset, reset_prev);
      /* Delete nested objects, even if they are the same object. */
      if ( reset->command == 'P' && (reset->arg3 > 0 ||
           pReset->command != 'P' || reset->extra-1 == pReset->extra) &&
          (!reset->arg3 || reset->arg3 == pReset->arg1) )
        DEL_RESET(pArea, reset, reset_prev);
      if ( reset->command == 'B' &&
          (reset->arg2 & BIT_RESET_TYPE_MASK) == BIT_RESET_OBJECT &&
          (!reset->arg1 || reset->arg1 == pReset->arg1) )
        DEL_RESET(pArea, reset, reset_prev);

      /* Break when a new object of same type is found */
      if ( (reset->command == 'O' || reset->command == 'P' ||
            reset->command == 'G' || reset->command == 'E') &&
           reset->arg1 == pReset->arg1 )
        break;
    }
  }
  unlink_reset(pArea, pReset);
  return;
}
#undef DEL_RESET

RESET_DATA *find_oreset(CHAR_DATA *ch, AREA_DATA *pArea,
			ROOM_INDEX_DATA *pRoom, const std::string& name)
{
  RESET_DATA *reset;
  
  if ( name.empty() )
  {
    for ( reset = pArea->last_reset; reset; reset = reset->prev )
    {
      if ( !is_room_reset(reset, pRoom, pArea) )
        continue;
      switch(reset->command)
      {
      default:
        continue;
      case 'O': case 'E': case 'G': case 'P':
        break;
      }
      break;
    }
    if ( !reset )
      send_to_char( "No object resets in list.\n", ch );
    return reset;
  }
  else
  {
    std::string arg;
    int cnt = 0, num = number_argument(name, arg);
    OBJ_INDEX_DATA *pObjTo = NULL;
    
    for ( reset = pArea->first_reset; reset; reset = reset->next )
    {
      if ( !is_room_reset(reset, pRoom, pArea) )
        continue;
      switch(reset->command)
      {
      default:
        continue;
      case 'O': case 'E': case 'G': case 'P':
        break;
      }
      if ( (pObjTo = get_obj_index(reset->arg1)) &&
            is_name(arg, pObjTo->name) && ++cnt == num )
        break;
    }
    if ( !pObjTo || !reset )
    {
      send_to_char( "To object not in reset list.\n", ch );
      return NULL;
    }
  }
  return reset;
}

RESET_DATA *find_mreset(CHAR_DATA *ch, AREA_DATA *pArea,
			ROOM_INDEX_DATA *pRoom, const std::string& name)
{
  RESET_DATA *reset;
  
  if ( name.empty() )
  {
    for ( reset = pArea->last_reset; reset; reset = reset->prev )
    {
      if ( !is_room_reset(reset, pRoom, pArea) )
        continue;
      switch(reset->command)
      {
      default:
        continue;
      case 'M':
        break;
      }
      break;
    }
    if ( !reset )
      send_to_char( "No mobile resets in list.\n", ch );
    return reset;
  }
  else
  {
    std::string arg;
    int cnt = 0, num = number_argument(name, arg);
    MOB_INDEX_DATA *pMob = NULL;
    
    for ( reset = pArea->first_reset; reset; reset = reset->next )
    {
      if ( !is_room_reset(reset, pRoom, pArea) )
        continue;
      switch(reset->command)
      {
      default:
        continue;
      case 'M':
        break;
      }
      if ( (pMob = get_mob_index(reset->arg1)) &&
            is_name(arg, pMob->player_name) && ++cnt == num )
        break;
    }
    if ( !pMob || !reset )
    {
      send_to_char( "Mobile not in reset list.\n", ch );
      return NULL;
    }
  }
  return reset;
}

void edit_reset( CHAR_DATA *ch, const std::string &argument_in, AREA_DATA *pArea,
                 ROOM_INDEX_DATA *aRoom )
{
  std::string arg;
  RESET_DATA *pReset = NULL;
  RESET_DATA *reset;
  MOB_INDEX_DATA *pMob = NULL;
  ROOM_INDEX_DATA *pRoom;
  OBJ_INDEX_DATA *pObj;
  int num = 0;
  int vnum;
  std::string argument = argument_in;
  std::string origarg = argument_in;
  
  argument = one_argument(argument, arg);
  if ( arg.empty() || !str_cmp(arg, "?") )
  {
    const char *nm = (ch->substate == SUB_REPEATCMD ? "" : (aRoom ? "rreset "
            : "reset "));
    const char *rn = (aRoom ? "" : " [room#]");
    ch_printf(ch, "Syntax: %s<list|edit|delete|add|insert|place%s>\n",
        nm, (aRoom ? "" : "|area"));
    ch_printf( ch, "Syntax: %sremove <#>\n", nm );
    ch_printf( ch, "Syntax: %smobile <mob#> [limit]%s\n", nm, rn );
    ch_printf( ch, "Syntax: %sobject <obj#> [limit [room%s]]\n", nm, rn );
    ch_printf( ch, "Syntax: %sobject <obj#> give <mob name> [limit]\n", nm );
    ch_printf( ch, "Syntax: %sobject <obj#> equip <mob name> <location> "
        "[limit]\n", nm );
    ch_printf( ch, "Syntax: %sobject <obj#> put <to_obj name> [limit]\n",
        nm );
    ch_printf( ch, "Syntax: %shide <obj name>\n", nm );
    ch_printf( ch, "Syntax: %strap <obj name> <type> <charges> <flags>\n",
        nm );
    ch_printf( ch, "Syntax: %strap room <type> <charges> <flags>\n", nm );
    ch_printf( ch, "Syntax: %sbit <set|toggle|remove> door%s <dir> "
        "<exit flags>\n", nm, rn );
    ch_printf( ch, "Syntax: %sbit <set|toggle|remove> object <obj name> "
        "<extra flag>\n", nm );
    ch_printf( ch, "Syntax: %sbit <set|toggle|remove> mobile <mob name> "
        "<affect flag>\n", nm );
    ch_printf( ch, "Syntax: %sbit <set|toggle|remove> room%s <room flag>"
        "\n", nm, rn );
    ch_printf( ch, "Syntax: %srandom <last dir>%s\n", nm, rn );
    if ( !aRoom )
    {
      send_to_char( "\n[room#] will default to the room you are in, "
          "if unspecified.\n", ch );
    }
    return;
  }
  if ( !str_cmp(arg, "on") )
  {
    CHECK_SUBRESTRICTED( ch );
    ch->substate = SUB_REPEATCMD;
    ch->dest_buf = (aRoom ? (void *)aRoom : (void *)pArea);
    send_to_char( "Reset mode on.\n", ch );
    return;
  }
  if ( !aRoom && !str_cmp(arg, "area") )
  {
    if ( !pArea->first_reset )
    {
      send_to_char( "You don't have any resets defined.\n", ch );
      return;
    }
    num = pArea->nplayer;
    pArea->nplayer = 0;
    if ( !ch->game )
    {
      send_to_char( "Reset_area not called because you don't have a game context.\n", ch );
      return;
    }
    reset_area(ch->game, pArea);
    pArea->nplayer = num;
    send_to_char( "Done.\n", ch );
    return;
  }
  
  if ( !str_cmp(arg, "list") )
  {
    int start, end;
    
    argument = one_argument(argument, arg);
    start = is_number(arg) ? strtoi(arg) : -1;
    argument = one_argument(argument, arg);
    end   = is_number(arg) ? strtoi(arg) : -1;
    list_resets(ch, pArea, aRoom, start, end);
    return;
  }
  
  if ( !str_cmp(arg, "edit") )
  {
    argument = one_argument(argument, arg);
    if ( arg.empty() || !is_number(arg) )
    {
      send_to_char( "Usage: reset edit <number> <command>\n", ch );
      return;
    }
    num = strtoi(arg);
    if ( !(pReset = find_reset(pArea, aRoom, num)) )
    {
      send_to_char( "Reset not found.\n", ch );
      return;
    }
    if ( !(reset = parse_reset(pArea, argument, ch)) )
    {
      send_to_char( "Error in reset.  Reset not changed.\n", ch );
      return;
    }
    reset->game = pArea->game;
    reset->prev = pReset->prev;
    reset->next = pReset->next;
    if ( !pReset->prev )
      pArea->first_reset = reset;
    else
      pReset->prev->next = reset;
    if ( !pReset->next )
      pArea->last_reset  = reset;
    else
      pReset->next->prev = reset;
    if ( pArea->last_mob_reset == pReset )
      pArea->last_mob_reset = reset->command == 'M' ? reset : nullptr;
    if ( pArea->last_obj_reset == pReset )
      pArea->last_obj_reset = reset->command == pReset->command ? reset : nullptr;
    free_reset(pReset);
    send_to_char( "Done.\n", ch );
    return;
  }
  if ( !str_cmp(arg, "add") )
  {
    if ( (pReset = parse_reset(pArea, argument, ch)) == NULL )
    {
      send_to_char( "Error in reset.  Reset not added.\n", ch );
      return;
    }
    add_reset(pArea, pReset->command, pReset->extra, pReset->arg1,
        pReset->arg2, pReset->arg3);
    free_reset(pReset);
    send_to_char( "Done.\n", ch );
    return;
  }
  if ( !str_cmp(arg, "place") )
  {
    if ( (pReset = parse_reset(pArea, argument, ch)) == NULL )
    {
      send_to_char( "Error in reset.  Reset not added.\n", ch );
      return;
    }
    RESET_DATA *placed = place_reset(pArea, pReset->command, pReset->extra, pReset->arg1,
        pReset->arg2, pReset->arg3);
    free_reset(pReset);
    if ( !placed )
    {
      send_to_char("Error in reset. Reset not placed.\n", ch);
      return;
    }
    send_to_char( "Done.\n", ch );
    return;
  }
  if ( !str_cmp(arg, "insert") )
  {
    argument = one_argument(argument, arg);
    if ( arg.empty() || !is_number(arg) )
    {
      send_to_char( "Usage: reset insert <number> <command>\n", ch );
      return;
    }
    num = strtoi(arg);
    if ( (reset = find_reset(pArea, aRoom, num)) == NULL )
    {
      send_to_char( "Reset not found.\n", ch );
      return;
    }
    if ( (pReset = parse_reset(pArea, argument, ch)) == NULL )
    {
      send_to_char( "Error in reset.  Reset not inserted.\n", ch );
      return;
    }
    pReset->game = pArea->game;
    INSERT(pReset, reset, pArea->first_reset, next, prev);
    send_to_char( "Done.\n", ch );
    return;
  }
  if ( !str_cmp(arg, "delete") )
  {
    argument = one_argument(argument, arg);
    const int start = is_number(arg) ? strtoi(arg) : 0;
    argument = one_argument(argument, arg);
    const int end = arg.empty() ? start : (is_number(arg) ? strtoi(arg) : 0);
    if ( start <= 0 || end < start || !argument.empty() )
    {
      send_to_char( "Usage: reset delete <start> [end]\n", ch );
      return;
    }
    std::vector<RESET_DATA *> selected;
    for ( pReset = pArea->first_reset; pReset; pReset = reset )
    {
      reset = pReset->next;
      if ( !is_room_reset(pReset, aRoom, pArea) )
        continue;
      if ( start > ++num )
        continue;
      if ( num > end )
        break;
      selected.push_back(pReset);
    }
    for ( RESET_DATA *entry : selected )
      unlink_reset(pArea, entry);
    if ( selected.empty() )
      send_to_char( "Reset not found.\n", ch );
    else
      send_to_char( "Done.\n", ch );
    return;
  }
  
  if ( !str_cmp(arg, "remove") )
  {
    int iarg;
    
    argument = one_argument(argument, arg);
    if ( arg.empty() || !is_number(arg) )
    {
      send_to_char( "Delete which reset?\n", ch );
      return;
    }
    iarg = strtoi(arg);
    for ( pReset = pArea->first_reset; pReset; pReset = pReset->next )
    {
      if ( is_room_reset( pReset, aRoom, pArea ) && ++num == iarg )
        break;
    }
    if ( !pReset )
    {
      send_to_char( "Reset does not exist.\n", ch );
      return;
    }
    delete_reset( pArea, pReset );
    send_to_char( "Reset deleted.\n", ch );
    return;
  }
  if ( !str_prefix( arg, "mobile" ) )
  {
    argument = one_argument(argument, arg);
    if ( arg.empty() || !is_number(arg) )
    {
      send_to_char( "Reset which mobile vnum?\n", ch );
      return;
    }
    if ( !(pMob = get_mob_index(strtoi(arg))) )
    {
      send_to_char( "Mobile does not exist.\n", ch );
      return;
    }
    argument = one_argument(argument, arg);
    if ( arg.empty() )
      num = 1;
    else if ( !is_number(arg) )
    {
      send_to_char( "Reset how many mobiles?\n", ch );
      return;
    }
    else
      num = strtoi(arg);
    if ( !(pRoom = find_room(ch, argument, aRoom)) )
      return;
    pReset = make_area_reset(pArea, 'M', 0, pMob->vnum, num, pRoom->vnum);
    LINK(pReset, pArea->first_reset, pArea->last_reset, next, prev);
    send_to_char( "Mobile reset added.\n", ch );
    return;
  }
  if ( !str_prefix(arg, "object") )
  {
    argument = one_argument(argument, arg);
    if ( arg.empty() || !is_number(arg) )
    {
      send_to_char( "Reset which object vnum?\n", ch );
      return;
    }
    if ( !(pObj = get_obj_index(strtoi(arg))) )
    {
      send_to_char( "Object does not exist.\n", ch );
      return;
    }
    argument = one_argument(argument, arg);
    if ( arg.empty() )
      arg = "room";
    if ( !str_prefix( arg, "put" ) )
    {
      argument = one_argument(argument, arg);
      if ( !(reset = find_oreset(ch, pArea, aRoom, arg)) )
        return;
      /* Put in_objects after hide and trap resets */
      while ( reset->next && (reset->next->command == 'H' ||
              reset->next->command == 'T' || reset->next->command == 'B') )
        reset = reset->next;
      argument = one_argument(argument, arg);
      if ( (vnum = strtoi(arg)) < 1 )
        vnum = 1;
      pReset = make_area_reset(pArea, 'P', reset->extra+1, pObj->vnum, vnum, 0);
      /* Grumble.. insert puts pReset before reset, and we need it after,
         so we make a hackup and reverse all the list params.. :P.. */
      INSERT(pReset, reset, pArea->last_reset, prev, next);
      send_to_char( "Object reset in object created.\n", ch );
      return;
    }
    if ( !str_prefix( arg, "give" ) )
    {
      argument = one_argument(argument, arg);
      if ( !(reset = find_mreset(ch, pArea, aRoom, arg)) )
        return;
      while ( reset->next && reset->next->command == 'B' )
        reset = reset->next;
      argument = one_argument(argument, arg);
      if ( (vnum = strtoi(arg)) < 1 )
        vnum = 1;
      pReset = make_area_reset(pArea, 'G', 1, pObj->vnum, vnum, 0);
      INSERT(pReset, reset, pArea->last_reset, prev, next);
      send_to_char( "Object reset to mobile created.\n", ch );
      return;
    }
    if ( !str_prefix( arg, "equip" ) )
    {
      argument = one_argument(argument, arg);
      if ( !(reset = find_mreset(ch, pArea, aRoom, arg)) )
        return;
      while ( reset->next && reset->next->command == 'B' )
        reset = reset->next;
      argument = one_argument(argument, arg);
      num = get_wearloc(arg);
      if ( num < 0 )
      {
        send_to_char( "Reset object to which location?\n", ch );
        return;
      }
      for ( pReset = reset->next; pReset; pReset = pReset->next )
      {
        if ( pReset->command == 'M' )
          break;
        if ( pReset->command == 'E' && pReset->arg3 == num )
        {
          send_to_char( "Mobile already has an item equipped there.\n", ch);
          return;
        }
      }
      argument = one_argument(argument, arg);
      if ( (vnum = strtoi(arg)) < 1 )
        vnum = 1;
      pReset = make_area_reset(pArea, 'E', 1, pObj->vnum, vnum, num);
      INSERT(pReset, reset, pArea->last_reset, prev, next);
      send_to_char( "Object reset equipped by mobile created.\n", ch );
      return;
    }
    int limit = 1;
    if ( is_number(arg) )
    {
      limit = UMAX(1, strtoi(arg));
      argument = one_argument(argument, arg);
    }
    if ( arg.empty() || !str_cmp(arg, "room") || is_number(arg) )
    {
      if ( !(pRoom = find_room(ch, is_number(arg) ? arg : argument, aRoom)) )
        return;
      if ( pRoom->area != pArea )
      {
        send_to_char( "Cannot reset objects to other areas.\n", ch );
        return;
      }
      pReset = make_area_reset(pArea, 'O', 0, pObj->vnum, limit, pRoom->vnum);
      LINK(pReset, pArea->first_reset, pArea->last_reset, next, prev);
      send_to_char( "Object reset added.\n", ch );
      return;
    }
    send_to_char( "Reset object to where?\n", ch );
    return;
  }
  if ( !str_cmp(arg, "random") )
  {
    argument = one_argument(argument, arg);
    vnum = get_dir( arg );
    if ( vnum < 0 || vnum > 9 )
    {
      send_to_char( "Reset which random doors?\n", ch );
      return;
    }
    if ( vnum == 0 )
    {
      send_to_char( "There is no point in randomizing one door.\n", ch );
      return;
    }
    pRoom = find_room(ch, argument, aRoom);
    if ( !pRoom )
      return;
    if ( pRoom->area != pArea )
    {
      send_to_char( "Cannot randomize doors in other areas.\n", ch );
      return;
    }
    pReset = make_area_reset(pArea, 'R', 0, pRoom->vnum, vnum, 0);
    LINK(pReset, pArea->first_reset, pArea->last_reset, next, prev);
    send_to_char( "Reset random doors created.\n", ch );
    return;
  }
  if ( !str_cmp(arg, "trap") )
  {
    std::string oname;
    int chrg, value, extra = 0;
    bool isobj;
    reset = nullptr;
    
    argument = one_argument(argument, oname);
    argument = one_argument(argument, arg);
    num = is_number(arg) ? strtoi(arg) : -1;
    argument = one_argument(argument, arg);
    chrg = is_number(arg) ? strtoi(arg) : -1;
    isobj = is_name(argument, "obj");
    if ( isobj == is_name(argument, "room") )
    {
      send_to_char( "Reset: TRAP: Must specify ROOM or OBJECT\n", ch );
      return;
    }
    if ( !str_cmp(oname, "room") && !isobj )
    {
      if ( !aRoom && !ch->in_room )
      {
        send_to_char( "You are not in a room.\n", ch );
        return;
      }
      vnum = (aRoom ? aRoom->vnum : ch->in_room->vnum);
      extra = TRAP_ROOM;
    }
    else
    {
      if ( is_number(oname) && !isobj )
      {
        vnum = strtoi(oname);
        if ( !get_room_index(vnum) )
        {
          send_to_char( "Reset: TRAP: no such room\n", ch );
          return;
        }
        extra = TRAP_ROOM;
      }
      else
      {
        if ( !(reset = find_oreset(ch, pArea, aRoom, oname)) )
          return;
        vnum = 0;
        extra = TRAP_OBJ;
      }
    }
    if ( num < 1 || num > MAX_TRAPTYPE )
    {
      send_to_char( "Reset: TRAP: invalid trap type\n", ch );
      return;
    }
    if ( chrg < 0 || chrg > 10000 )
    {
      send_to_char( "Reset: TRAP: invalid trap charges\n", ch );
      return;
    }
    while ( !argument.empty() )
    {
      argument = one_argument(argument, arg);
      value = get_trapflag(arg);
      if ( value < 0 || value > 31 )
      {
        send_to_char( "Reset: TRAP: bad flag\n", ch );
        return;
      }
      SET_BIT(extra, 1U << value);
    }
    pReset = make_area_reset(pArea, 'T', extra, num, chrg, vnum);
    if ( reset )
      INSERT(pReset, reset, pArea->last_reset, prev, next);
    else
      LINK(pReset, pArea->first_reset, pArea->last_reset, next, prev);
    send_to_char( "Trap created.\n", ch );
    return;
  }
  if ( !str_cmp(arg, "bit") )
  {
    int (*flfunc)(const std::string& type);
    int flags = 0;
    std::string option;
    std::string parg;
    
    argument = one_argument(argument, option);
    if ( option.empty() )
    {
      send_to_char( "You must specify SET, REMOVE, or TOGGLE.\n", ch );
      return;
    }
    num = 0;
    if ( !str_prefix(option, "set") )
      SET_BIT(num, BIT_RESET_SET);
    else if ( !str_prefix(option, "toggle") )
      SET_BIT(num, BIT_RESET_TOGGLE);
    else if ( str_prefix(option, "remove") )
    {
      send_to_char( "You must specify SET, REMOVE, or TOGGLE.\n", ch );
      return;
    }
    argument = one_argument(argument, option);
    parg = argument;
    argument = one_argument(argument, arg);
    if ( option.empty() )
    {
      send_to_char( "Must specify OBJECT, MOBILE, ROOM, or DOOR.\n", ch );
      return;
    }
    if ( !str_prefix(option, "door") )
    {
      SET_BIT(num, BIT_RESET_DOOR);
      if ( aRoom )
      {
        pRoom = aRoom;
        argument = parg;
      }
      else if ( !is_number(arg) )
      {
        pRoom = ch->in_room;
        argument = parg;
      }
      else if ( !(pRoom = find_room(ch, arg, aRoom)) )
        return;
      if ( !pRoom )
      {
        send_to_char( "You are not in a room.\n", ch );
        return;
      }
      argument = one_argument(argument, arg);
      if ( arg.empty() )
      {
        send_to_char( "Must specify direction.\n", ch );
        return;
      }
      vnum = get_dir(arg);
      if ( vnum < 0 )
      {
        send_to_char( "Invalid direction.\n", ch );
        return;
      }
      SET_BIT(num, (unsigned int)vnum << BIT_RESET_DOOR_THRESHOLD);
      vnum = pRoom->vnum;
      flfunc = &get_exflag;
      reset = NULL;
    }
    else if ( !str_prefix(option, "object") )
    {
      SET_BIT(num, BIT_RESET_OBJECT);
      vnum = 0;
      flfunc = &get_oflag;
      if ( !(reset = find_oreset(ch, pArea, aRoom, arg)) )
        return;
    }
    else if ( !str_prefix(option, "mobile") )
    {
      SET_BIT(num, BIT_RESET_MOBILE);
      vnum = 0;
      flfunc = &get_aflag;
      if ( !(reset = find_mreset(ch, pArea, aRoom, arg)) )
        return;
    }
    else if ( !str_prefix(option, "room") )
    {
      SET_BIT(num, BIT_RESET_ROOM);
      if ( aRoom )
      {
        pRoom = aRoom;
        argument = parg;
      }
      else if ( !is_number(arg) )
      {
        pRoom = ch->in_room;
        argument = parg;
      }
      else if ( !(pRoom = find_room(ch, arg, aRoom)) )
        return;
      if ( !pRoom )
      {
        send_to_char( "You are not in a room.\n", ch );
        return;
      }
      vnum = pRoom->vnum;
      flfunc = &reset_get_rflag;
      reset = NULL;
    }
    else
    {
      send_to_char( "Must specify OBJECT, MOBILE, ROOM, or DOOR.\n", ch );
      return;
    }
    const bool door_flag = (num & BIT_RESET_TYPE_MASK) == BIT_RESET_DOOR;
    bool has_flag = false;
    while ( !argument.empty() )
    {
      int value;
      argument = one_argument(argument, arg);
      value = (*flfunc)(arg);
      if ( door_flag )
      {
        if ( value < 0 || value > 31 )
        {
          send_to_char( "Reset: BIT: bad flag\n", ch );
          return;
        }
        SET_BIT(flags, 1U << value);
      }
      else
      {
        if ( value < 0 || value >= MAX_BITS )
        {
          send_to_char( "Reset: BIT: bad flag\n", ch );
          return;
        }
        if ( has_flag )
        {
          send_to_char("Use one flag per object, mobile, or room bit reset.\n", ch);
          return;
        }
        flags = value;
      }
      has_flag = true;
    }
    if ( !has_flag )
    {
      send_to_char( "Set which flags?\n", ch );
      return;
    }
    pReset = make_area_reset(pArea, 'B', 1, vnum, num, flags);
    if ( reset )
      INSERT(pReset, reset, pArea->last_reset, prev, next);
    else
      LINK(pReset, pArea->first_reset, pArea->last_reset, next, prev);
    send_to_char( "Bitvector reset created.\n", ch );
    return;
  }
  if ( !str_cmp(arg, "hide") )
  {
    argument = one_argument(argument, arg);
    if ( !(reset = find_oreset(ch, pArea, aRoom, arg)) )
      return;
    pReset = make_area_reset(pArea, 'H', 1, 0, 0, 0);
    INSERT(pReset, reset, pArea->last_reset, prev, next);
    send_to_char( "Object hide reset created.\n", ch );
    return;
  }
  if ( ch->substate == SUB_REPEATCMD )
  {
    void *saved_dest_buf = ch->dest_buf;
    ch->substate = SUB_NONE;
    interpret(ch, origarg);
    if ( char_died(ch) )
      return;
    if ( ch->substate == SUB_NONE
    &&   ch->editor == nullptr
    &&   get_timerptr(ch, TIMER_DO_FUN) == nullptr
    &&   ch->dest_buf == saved_dest_buf
    &&   (!ch->desc || (ch->desc->connected != CON_EDITING && ch->desc->olc == nullptr)) )
    {
      ch->substate = SUB_REPEATCMD;
      ch->last_cmd = (aRoom ? do_rreset : do_reset);
    }
  }
  else
    edit_reset(ch, "", pArea, aRoom);
  return;
}

void do_reset( CHAR_DATA *ch, char *argument )
{
  AREA_DATA *pArea = NULL;
  std::string arg;
  std::string parg;
  std::string argstr = argument;
  
  if ( !ch )
    return;

  parg = one_argument(argstr, arg);
  if ( ch->substate == SUB_REPEATCMD )
  {
    pArea = (AREA_DATA *) ch->dest_buf;
    if ( !str_cmp(arg, "done") || !str_cmp(arg, "off") )
    {
      send_to_char( "Reset mode off.\n", ch );
      ch->substate = SUB_NONE;
      ch->dest_buf = NULL;
      return;
    }
    if ( !pArea )
    {
      send_to_char("Your area pointer got lost.  Reset mode off.\n", ch);
      bug("do_reset: %s's dest_buf is NULL", ch->name ? ch->name : "(unknown)");
      ch->substate = SUB_NONE;
      ch->dest_buf = NULL;
      return;
    }
    if ( (!ch->pcdata || pArea != ch->pcdata->area)
    &&   (!ch->in_room || pArea != ch->in_room->area) )
    {
      AREA_DATA *tmp;
      GameContext *ctx = resolve_game_context(ch->game);
      
      for ( tmp = ctx->first_build; tmp; tmp = tmp->next )
        if ( tmp == pArea )
          break;
      if ( !tmp )
        for ( tmp = ctx->first_area; tmp; tmp = tmp->next )
          if ( tmp == pArea )
            break;
      if ( !tmp )
      {
        send_to_char("Your area pointer got lost.  Reset mode off.\n", ch);
        bug("do_reset: %s's dest_buf points to invalid area",
            ch->name ? ch->name : "(unknown)");
        ch->substate = SUB_NONE;
        ch->dest_buf = NULL;
        return;
      }
    }
    if ( arg.empty() )
    {
      ch_printf(ch, "Editing resets for area: %s\n", pArea->name ? pArea->name : "(none)");
      return;
    }
  }
  if ( !pArea )
  {
    if ( get_trust(ch) > LEVEL_GOD )
    {
      std::string fname;
      
      fname = str_printf("%s.are", capitalize(arg).c_str());
      for ( pArea = resolve_game_context(ch->game)->first_build; pArea; pArea = pArea->next )
        if ( !str_cmp(fname, pArea->filename) )
        {
          argstr = parg;
          break;
        }
      if ( !pArea && ch->pcdata )
        pArea = ch->pcdata->area;
      if ( !pArea && ch->in_room )
        pArea = ch->in_room->area;
    }
    else
      pArea = (ch->pcdata ? ch->pcdata->area : NULL);
  }
  if ( !pArea )
  {
    send_to_char( "You do not have an assigned area.\n", ch );
    return;
  }
  edit_reset(ch, argstr, pArea, NULL);
  return;
}

void do_rreset( CHAR_DATA *ch, char *argument )
{
  ROOM_INDEX_DATA *pRoom;
  std::string arg;
  std::string argstr = argument ? argument : "";

  if ( !ch )
    return;

  if ( ch->substate == SUB_REPEATCMD )
  {
    one_argument(argstr, arg);
    if ( !str_cmp(arg, "done") || !str_cmp(arg, "off") )
    {
      send_to_char( "Reset mode off.\n", ch );
      ch->substate = SUB_NONE;
      ch->dest_buf = NULL;
      return;
    }
    pRoom = (ROOM_INDEX_DATA *) ch->dest_buf;
    if ( !pRoom )
    {
      send_to_char( "Your room pointer got lost.  Reset mode off.\n", ch );
      bug("do_rreset: %s's dest_buf is NULL", ch->name ? ch->name : "(unknown)");
      ch->substate = SUB_NONE;
      ch->dest_buf = NULL;
      return;
    }
    if ( pRoom != ch->in_room )
    {
      GameContext *ctx = resolve_game_context(ch->game);
      ROOM_INDEX_DATA *tmp = NULL;
      for ( int iHash = 0; iHash < MAX_KEY_HASH && !tmp; iHash++ )
        for ( ROOM_INDEX_DATA *r = ctx->room_index_hash[iHash]; r; r = r->next )
          if ( r == pRoom )
          {
            tmp = r;
            break;
          }
      if ( !tmp )
      {
        send_to_char( "Your room pointer got lost.  Reset mode off.\n", ch );
        bug("do_rreset: %s's dest_buf points to invalid room", ch->name ? ch->name : "(unknown)");
        ch->substate = SUB_NONE;
        ch->dest_buf = NULL;
        return;
      }
    }
    if ( !pRoom->area )
    {
      send_to_char( "Your room pointer got lost.  Reset mode off.\n", ch );
      bug("do_rreset: %s's room has NULL area", ch->name ? ch->name : "(unknown)");
      ch->substate = SUB_NONE;
      ch->dest_buf = NULL;
      return;
    }
    if ( arg.empty() )
    {
      ch_printf(ch, "Editing resets for room #%d: %s\n",
                pRoom->vnum, pRoom->name ? pRoom->name : "(none)");
      return;
    }
  }
  else
    pRoom = ch->in_room;

  if ( !pRoom || !pRoom->area )
  {
    send_to_char( "You are not in a valid room.\n", ch );
    return;
  }
  if ( !can_rmodify(ch, pRoom) )
  {
    if ( ch->substate == SUB_REPEATCMD )
    {
      ch->substate = SUB_NONE;
      ch->dest_buf = NULL;
    }
    return;
  }
  edit_reset(ch, argstr, pRoom->area, pRoom);
  return;
}

void add_obj_reset( AREA_DATA *pArea, char cm, OBJ_DATA *obj, int v2, int v3 )
{
  OBJ_DATA *inobj;
  static int iNest;
  
  if ( (cm == 'O' || cm == 'P') && obj->pIndexData->vnum == OBJ_VNUM_TRAP )
  {
    if ( cm == 'O' )
      add_reset(pArea, 'T', obj->value[3], obj->value[1], obj->value[0], v3);
    return;
  }
  add_reset( pArea, cm, (cm == 'P' ? iNest : 1), obj->pIndexData->vnum,
  	     v2, v3 );
  /* Only add hide for in-room objects that are hidden and cant be moved, as
     hide is an update reset, not a load-only reset. */
  if ( cm == 'O' && IS_OBJ_STAT(obj, ITEM_HIDDEN) &&
      !BV_IS_SET(obj->wear_flags, ITEM_TAKE) )
    add_reset(pArea, 'H', 1, 0, 0, 0);
  for ( inobj = obj->first_content; inobj; inobj = inobj->next_content )
    if ( inobj->pIndexData->vnum == OBJ_VNUM_TRAP )
      add_obj_reset(pArea, 'O', inobj, 0, 0);
  if ( cm == 'P' )
    iNest++;
  for ( inobj = obj->first_content; inobj; inobj = inobj->next_content )
  {
    if ( inobj && inobj->pIndexData )
      add_obj_reset( pArea, 'P', inobj, 1, inobj->pIndexData->vnum );
    else
      add_obj_reset( pArea, 'P', inobj, 1, 0 );
  }
  if ( cm == 'P' )
    iNest--;
  return;
}

void instaroom( AREA_DATA *pArea, ROOM_INDEX_DATA *pRoom, bool dodoors )
{
  CHAR_DATA *rch;
  OBJ_DATA *obj;
  
  for ( rch = pRoom->first_person; rch; rch = rch->next_in_room )
  {
    if ( !IS_NPC(rch) )
      continue;
    add_reset( pArea, 'M', 1, rch->pIndexData->vnum, rch->pIndexData->count,
               pRoom->vnum );
    for ( obj = rch->first_carrying; obj; obj = obj->next_content )
    {
      if ( obj->wear_loc == WEAR_NONE )
        add_obj_reset( pArea, 'G', obj, 1, 0 );
      else
        add_obj_reset( pArea, 'E', obj, 1, obj->wear_loc );
    }
  }
  for ( obj = pRoom->first_content; obj; obj = obj->next_content )
  {
    if ( obj->item_type == ITEM_SPACECRAFT )
       continue;
    add_obj_reset( pArea, 'O', obj, 1, pRoom->vnum );
  }
  if ( dodoors )
  {
    EXIT_DATA *pexit;

    for ( pexit = pRoom->first_exit; pexit; pexit = pexit->next )
    {
      int state = 0;
    
      if ( !BV_IS_SET( pexit->exit_info, EXFLAG_ISDOOR ) )
        continue;
      if ( BV_IS_SET( pexit->exit_info, EXFLAG_CLOSED ) )
      {
        if ( BV_IS_SET( pexit->exit_info, EXFLAG_LOCKED ) )
          state = 2;
        else
          state = 1;
      }
      add_reset( pArea, 'D', 0, pRoom->vnum, pexit->vdir, state );
    }
  }
  return;
}

void wipe_resets( AREA_DATA *pArea, ROOM_INDEX_DATA *pRoom )
{
  RESET_DATA *pReset;
  
  for ( pReset = pArea->first_reset; pReset; )
  {
    if ( pReset->command != 'R' && is_room_reset( pReset, pRoom, pArea ) )
    {
      /* Resets always go forward, so we can safely use the previous reset,
         providing it exists, or first_reset if it doesnt.  -- Altrag */
      RESET_DATA *prev = pReset->prev;
      
      delete_reset(pArea, pReset);
      pReset = (prev ? prev->next : pArea->first_reset);
    }
    else
      pReset = pReset->next;
  }
  return;
}

void do_instaroom( CHAR_DATA *ch, char *argument )
{
  AREA_DATA *pArea;
  ROOM_INDEX_DATA *pRoom;
  bool dodoors;
  std::string arg;
  std::string argstr = argument;

  if ( IS_NPC(ch) || get_trust(ch) < LEVEL_SAVIOR || !ch->pcdata ||
      !ch->pcdata->area )
  {
    send_to_char( "You don't have an assigned area to create resets for.\n",
        ch );
    return;
  }
  argstr = one_argument(argstr, arg);
  if ( !str_cmp(argstr, "nodoors") )
    dodoors = FALSE;
  else
    dodoors = TRUE;
  pArea = ch->pcdata->area;
  if ( !(pRoom = find_room(ch, arg, NULL)) )
  {
    send_to_char( "Room doesn't exist.\n", ch );
    return;
  }
  if ( !can_rmodify(ch, pRoom) )
    return;
  if ( pRoom->area != pArea && get_trust(ch) < LEVEL_GREATER )
  {
    send_to_char( "You cannot reset that room.\n", ch );
    return;
  }
  if ( pArea->first_reset )
    wipe_resets(pArea, pRoom);
  instaroom(pArea, pRoom, dodoors);
  send_to_char( "Room resets installed.\n", ch );
}

void do_instazone( CHAR_DATA *ch, char *argument )
{
  AREA_DATA *pArea;
  int vnum;
  ROOM_INDEX_DATA *pRoom;
  bool dodoors;

  if ( IS_NPC(ch) || get_trust(ch) < LEVEL_SAVIOR || !ch->pcdata ||
      !ch->pcdata->area )
  {
    send_to_char( "You don't have an assigned area to create resets for.\n",
        ch );
    return;
  }
  if ( !str_cmp(argument, "nodoors") )
    dodoors = FALSE;
  else
    dodoors = TRUE;
  pArea = ch->pcdata->area;
  if ( pArea->first_reset )
    wipe_resets(pArea, NULL);
  for ( vnum = pArea->low_r_vnum; vnum <= pArea->hi_r_vnum; vnum++ )
  {
    if ( !(pRoom = get_room_index(vnum)) || pRoom->area != pArea )
      continue;
    instaroom( pArea, pRoom, dodoors );
  }
  send_to_char( "Area resets installed.\n", ch );
  return;
}

int generate_itemlevel( AREA_DATA *pArea, OBJ_INDEX_DATA *pObjIndex )
{
    int olevel;
    int min = UMAX(pArea->low_soft_range, 1);
    int max = UMIN(pArea->hi_soft_range, min + 15);

    if ( pObjIndex->level > 0 )
	olevel = UMIN(pObjIndex->level, MAX_LEVEL);
    else
	switch ( pObjIndex->item_type )
	{
	    default:		olevel = 0;				break;
	    case ITEM_PILL:	olevel = number_range(  min, max );	break;
	    case ITEM_POTION:	olevel = number_range(  min, max );	break;
	    case ITEM_DEVICE:	olevel = number_range(  min, max );	        break;
	    case ITEM_ARMOR:	olevel = number_range( min+4, max+1 );	break;
	    case ITEM_WEAPON:	olevel = number_range( min+4, max+1 );	break;
	}
    return olevel;
}

/* Find an object in a room so we can check it's dependents. Used by 'O' resets. */
OBJ_DATA *get_obj_room( OBJ_INDEX_DATA * pObjIndex, ROOM_INDEX_DATA * pRoomIndex )
{
   OBJ_DATA *obj;

   for( obj = pRoomIndex->first_content; obj; obj = obj->next_content )
   {
      if( obj->pIndexData == pObjIndex )
         return obj;
   }
   return NULL;
}

/*
 * Reset one area.
 */
void reset_area( GameContext *game, AREA_DATA *pArea )
{
  RESET_DATA *pReset;
  RESET_DATA *next_reset;
  CHAR_DATA *mob;
  OBJ_DATA *obj;
  OBJ_DATA *lastobj;
  ROOM_INDEX_DATA *pRoomIndex;
  MOB_INDEX_DATA *pMobIndex;
  OBJ_INDEX_DATA *pObjIndex;
  OBJ_INDEX_DATA *pObjToIndex;
  EXIT_DATA *pexit;
  OBJ_DATA *to_obj = NULL;
  int level = 0;
  EXIT_DATA *door_exit = NULL;
  FLAG_SET *fsplc = NULL;
    
  if ( !pArea )
  {
      bug( "reset_area: NULL pArea" );
      return;
  }
  
  mob = NULL;
  obj = NULL;
  lastobj = NULL;
  if ( !pArea->first_reset )
      return;
  level = 0;
  for ( pReset = pArea->first_reset; pReset; pReset = next_reset )
  {
      next_reset = pReset->next;
      auto prune_reset = [&]( bool is_parent )
      {
          // Keep a failed parent as a boundary until a builder can repair it.
          if ( !bootup && (!is_parent || !has_implicit_reset_dependents(pReset)) )
              unlink_reset(pArea, pReset);
      };
      switch( pReset->command )
      {
          default:
              bug( "%s: Reset_area: bad command %c.", pArea->filename, pReset->command );
              break;
            
          case 'M':
              mob = nullptr;
              obj = lastobj = nullptr;
              if ( !(pMobIndex = get_mob_index(pReset->arg1)) )
              {
                  bug( "%s: Reset_area: 'M': bad mob vnum %d.", pArea->filename, pReset->arg1 );
                  prune_reset(true);
                  continue;
              }
              if ( !(pRoomIndex = get_room_index(pReset->arg3)) )
              {
                  bug( "%s: Reset_area: 'M': bad room vnum %d.", pArea->filename, pReset->arg3 );
                  prune_reset(true);
                    continue;
              }
              if ( pMobIndex->count >= pReset->arg2 )
              {
                  mob = NULL;
                  break;
              }
              mob = create_mobile(game, pMobIndex);
              {
                  ROOM_INDEX_DATA *pRoomPrev = get_room_index(pReset->arg3 - 1);
                  
                  if ( pRoomPrev && BV_IS_SET(pRoomPrev->room_flags, ROOM_PET_SHOP) )
                    BV_SET_BIT(mob->act, ACT_PET);
              }
              if ( room_is_dark(pRoomIndex) )
                  BV_SET_BIT(mob->affected_by, AFF_INFRARED);
              char_to_room(mob, pRoomIndex);
              economize_mobgold(mob);
              level = URANGE(0, mob->top_level - 2, LEVEL_AVATAR);
              if ( mob->vip_flags.any() && pArea->planet )
                  pArea->planet->population++;
              break;
            
          case 'G':
          case 'E':
              obj = lastobj = nullptr;
              if ( !(pObjIndex = get_obj_index(pReset->arg1)) )
              {
                  bug( "%s: Reset_area: 'E' or 'G': bad obj vnum %d.", pArea->filename, pReset->arg1 );
                  prune_reset(true);
                    continue;
              }
              if ( !mob )
              {
                  lastobj = NULL;
                  break;
              }
              if ( mob->pIndexData->pShop )
              {
                  int olevel = generate_itemlevel( pArea, pObjIndex );
                  obj = create_object(pObjIndex, olevel);
                  BV_SET_BIT(obj->objflags, ITEM_INVENTORY);
              }
              else
                  obj = create_object(pObjIndex, number_fuzzy(level));
              obj->level = URANGE(0, obj->level, LEVEL_AVATAR);
              obj = obj_to_char(obj, mob);
              if ( pReset->command == 'E' )
              {
                  if ( !obj || obj_extracted(obj) || obj->carried_by != mob )
                  {
                    bug( "%s: 'E' reset: can't give object %d to mob %d.", __func__,
                          pObjIndex->vnum, mob->pIndexData->vnum );
                    lastobj = nullptr;
                    break;
                  }
                  equip_char( mob, obj, pReset->arg3 );
                  if ( obj_extracted(obj) || obj->carried_by != mob )
                      obj = nullptr;
              }
              else if ( !obj || obj_extracted(obj) )
                  obj = nullptr;
              lastobj = obj;
              break;
            
          case 'O':
              obj = lastobj = nullptr;
              if ( !(pObjIndex = get_obj_index(pReset->arg1)) )
              {
                  bug( "%s: Reset_area: 'O': bad obj vnum %d.", pArea->filename, pReset->arg1 );
                  prune_reset(true);
                  continue;
              }
              if ( !(pRoomIndex = get_room_index(pReset->arg3)) )
              {
                  bug( "%s: Reset_area: 'O': bad room vnum %d.", pArea->filename, pReset->arg3 );
                  prune_reset(true);
                  continue;
              }
              if ( count_obj_list(pObjIndex, pRoomIndex->first_content) > 0 )
              {
                  if( !( obj = get_obj_room( pObjIndex, pRoomIndex ) ) )
                  {
                      obj = NULL;
                      lastobj = NULL;
                      break;
                  }                
                  lastobj = obj;
                  obj->objflags.copy_range_from(pObjIndex->objflags,ITEM_FIRST,ITEM_MAX); // Copies item flags from index to object to be reset.
                  for( int x = 0; x < 6; ++x )
                      obj->value[x] = pObjIndex->value[x];                
                  break;
              }
              obj = create_object(pObjIndex, number_fuzzy(generate_itemlevel(pArea, pObjIndex)));
              obj->level = UMIN(obj->level, LEVEL_AVATAR);
              //obj->cost = 0;
              obj = obj_to_room(obj, pRoomIndex);
              if ( obj_extracted(obj) )
                  obj = nullptr;
              lastobj = obj;
              break;
            
          case 'P':
              obj = nullptr;
              if ( !(pObjIndex = get_obj_index(pReset->arg1)) )
              {
                  bug( "%s: Reset_area: 'P': bad obj vnum %d.", pArea->filename, pReset->arg1 );
                  lastobj = nullptr;
                  prune_reset(true);
                  continue;
              }
              if ( pReset->arg3 > 0 )
              {
                  if ( !(pObjToIndex = get_obj_index(pReset->arg3)) )
                  {
                      bug( "%s: Reset_area: 'P': bad objto vnum %d.", pArea->filename, pReset->arg3 );
                      lastobj = nullptr;
                      prune_reset(true);
                      continue;
                  }
                  if ( pArea->nplayer > 0 ||
                    !(to_obj = get_obj_type(pObjToIndex)) ||
                      !to_obj->in_room ||
                      count_obj_list(pObjIndex, to_obj->first_content) > 0 )
                  {
                      lastobj = nullptr;
                      break;
                  }
                  lastobj = to_obj;
              }
              else
              {
                int iNest;
                
                if ( !lastobj || pReset->extra < 0 )
                {
                    if ( pReset->extra < 0 )
                        lastobj = nullptr;
                    break;
                }
                to_obj = lastobj;
                for ( iNest = 0; iNest < pReset->extra; iNest++ )
                    if ( !(to_obj = to_obj->last_content) )
                    {
                      bug( "%s: Reset_area: 'P': Invalid nesting obj %d.", pArea->filename, pReset->arg1 );
                      iNest = -1;
                      break;
                    }
                if ( iNest < 0 )
                {
                    lastobj = nullptr;
                    continue;
                }
              }
              obj = create_object(pObjIndex, number_fuzzy(UMAX(generate_itemlevel(pArea, pObjIndex),to_obj->level)));
              obj->level = UMIN(obj->level, LEVEL_AVATAR);
              obj = obj_to_obj(obj, to_obj);
              if ( obj_extracted(obj) )
                  obj = nullptr;
              break;
            
          case 'T':
              if ( IS_SET(pReset->extra, TRAP_OBJ) )
              {
                    /* We need to preserve obj for future 'T' and 'H' checks */
                    OBJ_DATA *pobj;
                    
                    if ( pReset->arg3 > 0 )
                    {
                        if ( !(pObjToIndex = get_obj_index(pReset->arg3)) )
                        {
                            bug( "%s: Reset_area: 'T': bad objto vnum %d.", pArea->filename, pReset->arg3 );
                            prune_reset(false);
                            continue;
                        }
                        if ( pArea->nplayer > 0 ||
                          !(to_obj = get_obj_type(pObjToIndex)) ||
                            (to_obj->carried_by && !IS_NPC(to_obj->carried_by)) ||
                            is_trapped(to_obj) )
                            break;
                    }
                    else
                    {
                        if ( !lastobj || !obj )
                            break;
                        to_obj = obj;
                    }
                    pobj = make_trap( pReset->arg2, pReset->arg1,
                          number_fuzzy(to_obj->level), pReset->extra );
                    obj_to_obj(pobj, to_obj);
              }
              else
              {
                  if ( !(pRoomIndex = get_room_index(pReset->arg3)) )
                  {
                      bug( "%s: Reset_area: 'T': bad room %d.", pArea->filename, pReset->arg3 );
                      prune_reset(false);
                      continue;
                  }
                  if ( pArea->nplayer > 0 ||
                      count_obj_list(get_obj_index(OBJ_VNUM_TRAP),
                        pRoomIndex->first_content) > 0 )
                      break;
                  to_obj = make_trap(pReset->arg2, pReset->arg1, 10, pReset->extra);
                  if ( to_obj )
                      obj_to_room(to_obj, pRoomIndex);
              }
              break;
            
          case 'H':
              if ( pReset->arg1 > 0 )
              {
                  if ( !(pObjToIndex = get_obj_index(pReset->arg1)) )
                  {
                      bug( "%s: Reset_area: 'H': bad objto vnum %d.", pArea->filename, pReset->arg1 );
                      prune_reset(false);
                      continue;
                  }
                  if ( pArea->nplayer > 0 ||
                    !(to_obj = get_obj_type(pObjToIndex)) ||
                      !to_obj->in_room ||
                      to_obj->in_room->area != pArea ||
                      IS_OBJ_STAT(to_obj, ITEM_HIDDEN) )
                      break;
              }
              else
              {
                  if ( !lastobj || !obj )
                    break;
                  to_obj = obj;
              }
              BV_SET_BIT(to_obj->objflags, ITEM_HIDDEN);
              break;
            
            case 'B':
              door_exit = NULL;
              fsplc = NULL;
              switch(pReset->arg2 & BIT_RESET_TYPE_MASK)
              {
                  case BIT_RESET_DOOR:
                    {
                        int doornum;
                        
                        if ( !(pRoomIndex = get_room_index(pReset->arg1)) )
                        {
                            bug( "%s: Reset_area: 'B': door: bad room vnum %d.", pArea->filename, pReset->arg1 );
                            prune_reset(false);
                            continue;
                        }
                        doornum = (pReset->arg2 & BIT_RESET_DOOR_MASK)
                                >> BIT_RESET_DOOR_THRESHOLD;
                        if ( !(pexit = get_exit(pRoomIndex, doornum)) )
                        {
                            door_exit = NULL;
                            break;
                        }
                        door_exit = pexit;
                    }
                    break;
                  case BIT_RESET_ROOM:
                    if ( !(pRoomIndex = get_room_index(pReset->arg1)) )
                        {
                            bug( "%s: Reset_area: 'B': room: bad room vnum %d.", pArea->filename, pReset->arg1 );
                            prune_reset(false);
                            continue;
                        }
                        fsplc = &pRoomIndex->room_flags;
                        door_exit = NULL;                        
                        break;
                  case BIT_RESET_OBJECT:
                    if ( pReset->arg1 > 0 )
                    {
                        if ( !(pObjToIndex = get_obj_index(pReset->arg1)) )
                        {
                            bug( "%s: Reset_area: 'B': object: bad objto vnum %d.", pArea->filename, pReset->arg1 );
                            prune_reset(false);
                            continue;
                        }
                        if ( !(to_obj = get_obj_type(pObjToIndex)) ||
                              !to_obj->in_room ||
                              to_obj->in_room->area != pArea )
                            continue;
                    }
                    else
                    {
                        if ( !lastobj || !obj )
                            continue;
                        to_obj = obj;
                    }
                    fsplc = &to_obj->objflags;
                    door_exit = NULL;
                    break;
                  case BIT_RESET_MOBILE:
                      if ( !mob )
                        continue;
                      fsplc = &mob->affected_by;
                      door_exit = NULL;
                      break;
                  default:
                      bug( "%s: Reset_area: 'B': bad options %d.", pArea->filename, pReset->arg2 );
                      continue;
              }

              if (fsplc) 
              {
                  if ( pReset->arg3 < 0 || pReset->arg3 >= MAX_BITS )
                  {
                      bug( "%s: Reset_area: 'B': bit %d out of range.", pArea->filename, pReset->arg3 );
                      fsplc = NULL;
                      continue;
                  }
                  if ( IS_SET(pReset->arg2, BIT_RESET_SET) )
                      BV_SET_BIT(*fsplc, pReset->arg3);
                  else if ( IS_SET(pReset->arg2, BIT_RESET_TOGGLE) )
                      BV_TOGGLE_BIT(*fsplc, pReset->arg3);
                  else
                      BV_REMOVE_BIT(*fsplc, pReset->arg3);
                  fsplc = NULL;
              }
              else if (door_exit)
              {
                  const uint32_t mask = static_cast<uint32_t>(pReset->arg3);
                  for (int bit = 0; bit < 32; ++bit)
                  {
                      if ((mask & (1U << bit)) == 0)
                          continue;
                      if ( IS_SET(pReset->arg2, BIT_RESET_SET) )
                          BV_SET_BIT(door_exit->exit_info, bit);
                      else if ( IS_SET(pReset->arg2, BIT_RESET_TOGGLE) )
                          BV_TOGGLE_BIT(door_exit->exit_info, bit);
                      else
                          BV_REMOVE_BIT(door_exit->exit_info, bit);
                  }
                  door_exit = NULL;
              }
              break;
            
          case 'D':
              if ( !(pRoomIndex = get_room_index(pReset->arg1)) )
              {
                  bug( "%s: Reset_area: 'D': bad room vnum %d.", pArea->filename, pReset->arg1 );
                  prune_reset(false);
                  continue;
              }
              if ( !(pexit = get_exit(pRoomIndex, pReset->arg2)) )
                  break;
              switch( pReset->arg3 )
              {
              case 0:
                    BV_REMOVE_BIT(pexit->exit_info, EXFLAG_CLOSED);
                    BV_REMOVE_BIT(pexit->exit_info, EXFLAG_LOCKED);
                    break;
                case 1:
                    BV_SET_BIT(   pexit->exit_info, EXFLAG_CLOSED);
                    BV_REMOVE_BIT(pexit->exit_info, EXFLAG_LOCKED);
                    if ( BV_IS_SET(pexit->exit_info, EXFLAG_xSEARCHABLE) )
                      BV_SET_BIT( pexit->exit_info, EXFLAG_SECRET);
                  break;
                case 2:
                    BV_SET_BIT(   pexit->exit_info, EXFLAG_CLOSED);
                    BV_SET_BIT(   pexit->exit_info, EXFLAG_LOCKED);
                    if ( BV_IS_SET(pexit->exit_info, EXFLAG_xSEARCHABLE) )
                      BV_SET_BIT( pexit->exit_info, EXFLAG_SECRET);
                  break;
              }
              break;
            
          case 'R':
              if ( !(pRoomIndex = get_room_index(pReset->arg1)) )
              {
                  bug( "%s: Reset_area: 'R': bad room vnum %d.", pArea->filename, pReset->arg1 );
                  prune_reset(false);
                  continue;
              }
              randomize_exits(pRoomIndex, pReset->arg2-1);
              break;
      }
  }
  
//fold_area( pArea, pArea->filename, FALSE );
  
  return;
}

void list_resets( CHAR_DATA *ch, AREA_DATA *pArea, ROOM_INDEX_DATA *pRoom,
		  int start, int end )
{
  RESET_DATA *pReset;
  ROOM_INDEX_DATA *room;
  MOB_INDEX_DATA *mob;
  OBJ_INDEX_DATA *obj, *obj2;
  OBJ_INDEX_DATA *lastobj;
  RESET_DATA *lo_reset;
//  bool found;
  int num = 0;
  const char *rname;
  const char *mname = "*NULL mob*";
  const char *oname = "Object: *NULL obj*";
  std::string buf, pbuf;
  
  if ( !ch || !pArea )
    return;
  room = NULL;
  mob = NULL;
  obj = NULL;
  lastobj = NULL;
  lo_reset = NULL;
//  found = FALSE;
  
  for ( pReset = pArea->first_reset; pReset; pReset = pReset->next )
  {
    if ( !is_room_reset(pReset, pRoom, pArea) )
      continue;
    ++num;
    buf = str_printf("%2d) ", num);
    pbuf.clear();
    switch( pReset->command )
    {
    default:
      pbuf = str_printf("*** BAD RESET: %c %d %d %d %d ***\n",
          pReset->command, pReset->extra, pReset->arg1, pReset->arg2,
          pReset->arg3);
      break;
    case 'M':
      if ( !(mob = get_mob_index(pReset->arg1)) )
        mname = "Mobile: *BAD VNUM*";
      else
        mname = mob->player_name;
      if ( !(room = get_room_index(pReset->arg3)) )
        rname = "Room: *BAD VNUM*";
      else
        rname = room->name;
      pbuf = str_printf("%s (%d) -> %s (%d) [%d]", mname, pReset->arg1, rname,
          pReset->arg3, pReset->arg2 );
      if ( !room )
        mob = NULL;
      if ( (room = get_room_index(pReset->arg3-1)) &&
            BV_IS_SET(room->room_flags, ROOM_PET_SHOP) )
        pbuf += " (pet)\n";
      else
        pbuf += "\n";
      break;
    case 'G':
    case 'E':
      if ( !mob )
        mname = "* ERROR: NO MOBILE! *";
      if ( !(obj = get_obj_index(pReset->arg1)) )
        oname = "Object: *BAD VNUM*";
      else
        oname = obj->name;
      pbuf = str_printf("%s (%d) -> %s (%s) [%d]", oname, pReset->arg1, mname,
          (pReset->command == 'G' ? "carry" : get_flag_name(wear_locs, pReset->arg3, WEAR_MAX)),
          pReset->arg2 );
      if ( mob && mob->pShop )
        pbuf += " (shop)\n";
      else
        pbuf += "\n";
      lastobj = obj;
      lo_reset = pReset;
      break;
    case 'O':
      if ( !(obj = get_obj_index(pReset->arg1)) )
        oname = "Object: *BAD VNUM*";
      else
        oname = obj->name;
      if ( !(room = get_room_index(pReset->arg3)) )
        rname = "Room: *BAD VNUM*";
      else
        rname = room->name;
      pbuf = str_printf("(object) %s (%d) -> %s (%d) [%d]\n", oname,
          pReset->arg1, rname, pReset->arg3, pReset->arg2 );
      if ( !room )
        obj = NULL;
      lastobj = obj;
      lo_reset = pReset;
      break;
    case 'P':
      if ( !(obj = get_obj_index(pReset->arg1)) )
        oname = "Object1: *BAD VNUM*";
      else
        oname = obj->name;
      obj2 = NULL;
      if ( pReset->arg3 > 0 )
      {
        obj2 = get_obj_index(pReset->arg3);
        rname = (obj2 ? obj2->name : "Object2: *BAD VNUM*");
        lastobj = obj2;
      }
      else if ( !lastobj )
        rname = "Object2: *NULL obj*";
      else if ( pReset->extra == 0 )
      {
        rname = lastobj->name;
        obj2 = lastobj;
      }
      else
      {
        int iNest;
        RESET_DATA *reset = lo_reset ? lo_reset->next : NULL;
        
        if ( !lo_reset || pReset->extra < 0 )
        {
          rname = "Object2: *BAD NESTING*";
          break;
        }
        for ( iNest = 0; iNest < pReset->extra; iNest++ )
        {
          for ( ; reset; reset = reset->next )
            if ( reset->command == 'O' || reset->command == 'G' ||
                 reset->command == 'E' || (reset->command == 'P' &&
                !reset->arg3 && reset->extra == iNest) )
              break;
          if ( !reset || reset->command != 'P' )
            break;
        }
        if ( !reset )
          rname = "Object2: *BAD NESTING*";
        else if ( !(obj2 = get_obj_index(reset->arg1)) )
          rname = "Object2: *NESTED BAD VNUM*";
        else
          rname = obj2->name;
      }
      pbuf = str_printf("(Put) %s (%d) -> %s (%d) [%d] {nest %d}\n", oname,
          pReset->arg1, rname, (obj2 ? obj2->vnum : pReset->arg3),
          pReset->arg2, pReset->extra );
      break;
    case 'T':
      pbuf = str_printf("TRAP: %d %d %d %d (%s)\n", pReset->extra, pReset->arg1,
          pReset->arg2, pReset->arg3, flag_string(pReset->extra, trap_flags));
      break;
    case 'H':
      if ( pReset->arg1 > 0 )
        if ( !(obj2 = get_obj_index(pReset->arg1)) )
          rname = "Object: *BAD VNUM*";
        else
          rname = obj2->name;
      else if ( !obj )
        rname = "Object: *NULL obj*";
      else
        rname = oname;
      pbuf = str_printf("Hide %s (%d)\n", rname,
          (pReset->arg1 > 0 ? pReset->arg1 : obj ? obj->vnum : 0));
      break;
    case 'B':
      {
      const flag_name *flag_table = nullptr;
      bool door_flags = false;
      
      pbuf += "BIT: ";

      if ( IS_SET(pReset->arg2, BIT_RESET_SET) )
      {
        pbuf += "Set: ";
      }
      else if ( IS_SET(pReset->arg2, BIT_RESET_TOGGLE) )
      {
        pbuf += "Toggle: ";
      }
      else
      {
        pbuf += "Remove: ";
      }
      switch(pReset->arg2 & BIT_RESET_TYPE_MASK)
      {
      case BIT_RESET_DOOR:
        {
        int door;
        
        if ( !(room = get_room_index(pReset->arg1)) )
          rname = "Room: *BAD VNUM*";
        else
          rname = room->name;
        door = (pReset->arg2 & BIT_RESET_DOOR_MASK)
             >> BIT_RESET_DOOR_THRESHOLD;
        door = URANGE(0, door, MAX_DIR+1);
        pbuf += str_printf("Exit %s%s (%d), Room %s (%d)", dir_name[door],
            (room && get_exit(room, door) ? "" : " (NO EXIT!)"), door,
            rname, pReset->arg1);
        }
        door_flags = true;
        break;
      case BIT_RESET_ROOM:
        if ( !(room = get_room_index(pReset->arg1)) )
          rname = "Room: *BAD VNUM*";
        else
          rname = room->name;
        pbuf += str_printf("Room %s (%d)", rname, pReset->arg1);
        flag_table = r_flags;
        break;
      case BIT_RESET_OBJECT:
        if ( pReset->arg1 > 0 )
          if ( !(obj2 = get_obj_index(pReset->arg1)) )
            rname = "Object: *BAD VNUM*";
          else
            rname = obj2->name;
        else if ( !obj )
          rname = "Object: *NULL obj*";
        else
          rname = oname;
        pbuf += str_printf("Object %s (%d)", rname,
            (pReset->arg1 > 0 ? pReset->arg1 : obj ? obj->vnum : 0));
        flag_table = obj_flag_table;

        break;
      case BIT_RESET_MOBILE:
        if ( pReset->arg1 > 0 )
        {
          MOB_INDEX_DATA *mob2;
          
          if ( !(mob2 = get_mob_index(pReset->arg1)) )
            rname = "Mobile: *BAD VNUM*";
          else
            rname = mob2->player_name;
        }
        else if ( !mob )
          rname = "Mobile: *NULL mob*";
        else
          rname = mname;
        pbuf += str_printf("Mobile %s (%d)", rname,
            (pReset->arg1 > 0 ? pReset->arg1 : mob ? mob->vnum : 0));
        flag_table = aff_flags;
        break;
      default:
        pbuf += str_printf("bad type %d", pReset->arg2 & BIT_RESET_TYPE_MASK);
        break;
      }
        if ( door_flags )
          pbuf += str_printf("; flags: %s [%d]\n", flag_string(pReset->arg3, (char* const*)ex_flags), pReset->arg3);
        else if ( flag_table )
        {
          const char *flag = flag_bit_name(pReset->arg3, flag_table);
          pbuf += str_printf("; flag: %s [%d]\n", flag ? flag : "unknown", pReset->arg3);
        }
        else
          pbuf += str_printf("; flags %d\n", pReset->arg3);
      }
      break;
    case 'D':
      {
      std::string ef_name;
      
      pReset->arg2 = URANGE(0, pReset->arg2, MAX_DIR+1);
      if ( !(room = get_room_index(pReset->arg1)) )
        rname = "Room: *BAD VNUM*";
      else
        rname = room->name;
      switch(pReset->arg3)
      {
      default:	ef_name = "(* ERROR *)";	break;
      case 0:	ef_name = "Open";		break;
      case 1:	ef_name = "Close";		break;
      case 2:	ef_name = "Close and lock";	break;
      }
      pbuf = str_printf("%s [%d] the %s%s [%d] door %s (%d)\n", ef_name.c_str(),
          pReset->arg3, dir_name[pReset->arg2],
          (room && get_exit(room, pReset->arg2) ? "" : " (NO EXIT!)"),
          pReset->arg2, rname, pReset->arg1);
      }
      break;
    case 'R':
      if ( !(room = get_room_index(pReset->arg1)) )
        rname = "Room: *BAD VNUM*";
      else
        rname = room->name;
      pbuf = str_printf("Randomize exits 0 to %d -> %s (%d)\n", pReset->arg2,
          rname, pReset->arg1);
      break;
    }

    buf += pbuf;

    if ( start == -1 || num >= start )
      send_to_char( buf, ch );
    if ( end != -1 && num >= end )
      break;
  }
  if ( num == 0 )
    send_to_char( "You don't have any resets defined.\n", ch );
  return;
}

/* Setup put nesting levels, regardless of whether or not the resets will
   actually reset, or if they're bugged. */
void renumber_put_resets( AREA_DATA *pArea )
{
  RESET_DATA *pReset, *lastobj = NULL;
  
  for ( pReset = pArea->first_reset; pReset; pReset = pReset->next )
  {
    switch(pReset->command)
    {
    default:
      break;
    case 'G': case 'E': case 'O':
      lastobj = pReset;
      break;
    case 'P':
      if ( pReset->arg3 == 0 )
      {
        if ( !lastobj )
          pReset->extra = 1000000;
        else if ( lastobj->command != 'P' || lastobj->arg3 > 0 )
          pReset->extra = 0;
        else
          pReset->extra = lastobj->extra+1;
        lastobj = pReset;
      }
    }
  }
  return;
}

/*
 * Create a new reset (for online building)			-Thoric
 */
RESET_DATA *make_reset( char letter, int extra, int arg1, int arg2, int arg3 )
{
	RESET_DATA *pReset;

	CREATE( pReset, RESET_DATA, 1 );
	pReset->command	= letter;
	pReset->extra	= extra;
	pReset->arg1	= arg1;
	pReset->arg2	= arg2;
	pReset->arg3	= arg3;
	top_reset++;	
	return pReset;
}

/*
 * Add a reset to an area				-Thoric
 */
RESET_DATA *add_reset( AREA_DATA *tarea, char letter, int extra, int arg1, int arg2, int arg3 )
{
    RESET_DATA *pReset;

    if ( !tarea )
    {
	bug( "add_reset: NULL area!" );
	return NULL;
    }

    letter = UPPER(letter);
    pReset = make_area_reset(tarea, letter, extra, arg1, arg2, arg3);
    switch( letter )
    {
	case 'M':  tarea->last_mob_reset = pReset;	break;
	case 'H':
	    if ( arg1 > 0 )
		break;
	    [[fallthrough]];
	case 'E':  case 'G':  case 'P':
	case 'O':  tarea->last_obj_reset = pReset;	break;
	case 'T':
	    if ( IS_SET( extra, TRAP_OBJ ) && arg1 == 0)
		tarea->last_obj_reset = pReset;
	    break;
    }

    LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
    return pReset;
}

/*
 * Place a reset into an area, insert sorting it		-Thoric
 */
RESET_DATA *place_reset( AREA_DATA *tarea, char letter, int extra, int arg1, int arg2, int arg3 )
{
    RESET_DATA *pReset, *tmp, *tmp2;

    if ( !tarea )
    {
	bug( "place_reset: NULL area!" );
	return NULL;
    }

    letter = UPPER(letter);
    if ( !letter || !strchr("DROMGEPTHB", letter) )
    {
	bug("place_reset: Bad reset type %c", letter);
	return NULL;
    }
    pReset = make_area_reset(tarea, letter, extra, arg1, arg2, arg3);
    switch( letter )
    {
	case 'M':  tarea->last_mob_reset = pReset;	break;
	case 'H':
	    if ( arg1 > 0 )
		break;
	    [[fallthrough]];
	case 'E':  case 'G':  case 'P':
	case 'O':  tarea->last_obj_reset = pReset;	break;
	case 'T':
	    if ( IS_SET( extra, TRAP_OBJ ) && arg1 == 0 )
		tarea->last_obj_reset = pReset;
	    break;
    }

    if ( tarea->first_reset )
    {
	switch( letter )
	{
	    case 'D':	case 'R':
		for ( tmp = tarea->last_reset; tmp; tmp = tmp->prev )
		    if ( tmp->command == letter )
			    break;
		if ( tmp )	/* organize by location */
		    for ( ; tmp && tmp->command == letter && tmp->arg1 > arg1; tmp = tmp->prev );
		if ( tmp )	/* organize by direction */
		    for ( ; tmp && tmp->command == letter && tmp->arg2 > arg2; tmp = tmp->prev );
		if ( tmp )
		    INSERT( pReset, tmp, tarea->first_reset, next, prev );
		else
		    LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
		return pReset;
	    case 'B':
		switch ( arg2 & BIT_RESET_TYPE_MASK )
		{
		    case BIT_RESET_DOOR:
		    case BIT_RESET_ROOM:
		    {
			RESET_DATA *insert_before = NULL;
			for ( tmp = tarea->last_reset; tmp; tmp = tmp->prev )
			{
			    const int tmp_type = tmp->arg2 & BIT_RESET_TYPE_MASK;
			    if ( tmp->command == 'B' && (tmp_type == BIT_RESET_DOOR || tmp_type == BIT_RESET_ROOM) )
			    {
				if ( tmp->arg1 <= arg1 )
				{
				    insert_before = tmp->next;
				    break;
				}
				insert_before = tmp;
			    }
			}
			if ( insert_before )
			    INSERT( pReset, insert_before, tarea->first_reset, next, prev );
			else
			    LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
			return pReset;
		    }
		    case BIT_RESET_MOBILE:
			tmp = tarea->last_mob_reset;
			if ( !tmp && arg1 > 0 )
			{
			    for ( tmp = tarea->last_reset; tmp; tmp = tmp->prev )
				if ( tmp->command == 'M' && tmp->arg1 == arg1 )
				    break;
			}
			if ( tmp )
			{
			    for ( tmp = tmp->next; tmp; tmp = tmp->next )
			    {
				if ( tmp->command != 'E' && tmp->command != 'G'
				&&   !(tmp->command == 'B' && (tmp->arg2 & BIT_RESET_TYPE_MASK) == BIT_RESET_MOBILE) )
				    break;
			    }
			    if ( tmp )
				INSERT( pReset, tmp, tarea->first_reset, next, prev );
			    else
				LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
			    return pReset;
			}
			break;
		    case BIT_RESET_OBJECT:
			if ( arg1 == 0 && (tmp = tarea->last_obj_reset) != NULL )
			{
			    for ( tmp = tmp->next; tmp; tmp = tmp->next )
			    {
				if ( tmp->command != 'P' && tmp->command != 'H' && tmp->command != 'T'
				&&   !(tmp->command == 'B' && (tmp->arg2 & BIT_RESET_TYPE_MASK) == BIT_RESET_OBJECT) )
				    break;
			    }
			    if ( tmp )
				INSERT( pReset, tmp, tarea->first_reset, next, prev );
			    else
				LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
			    return pReset;
			}
			for ( tmp = tarea->last_reset; tmp; tmp = tmp->prev )
			{
			    if ( (tmp->command == 'O' || tmp->command == 'G'
			    ||    tmp->command == 'E' || tmp->command == 'P')
			    &&   (arg1 == 0 || tmp->arg1 == arg1) )
			    {
				for ( tmp = tmp->next; tmp; tmp = tmp->next )
				{
				    if ( tmp->command != 'P' && tmp->command != 'H' && tmp->command != 'T'
				    &&   !(tmp->command == 'B' && (tmp->arg2 & BIT_RESET_TYPE_MASK) == BIT_RESET_OBJECT) )
					break;
				}
				if ( tmp )
				    INSERT( pReset, tmp, tarea->first_reset, next, prev );
				else
				    LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
				return pReset;
			    }
			}
			break;
		}
		break;
	    case 'M':	case 'O':
		/* find last reset of same type */
		for ( tmp = tarea->last_reset; tmp; tmp = tmp->prev )
		    if ( tmp->command == letter )
			break;
		tmp2 = tmp ? tmp->next : NULL;
		/* organize by location */
		for ( ; tmp; tmp = tmp->prev )
		    if ( tmp->command == letter && tmp->arg3 <= arg3 )
		    {
			tmp2 = tmp->next;
			/* organize by vnum */
			if ( tmp->arg3 == arg3 )
			  for ( ; tmp; tmp = tmp->prev )
			    if ( tmp->command == letter
//  	    &&   tmp->arg3 == tmp->arg3
			    &&   tmp->arg1 <= arg1 )
			    {
		    		tmp2 = tmp->next;
    				break;
			    }
		    break;
			}
		/* skip over E, G, or B(mobile) for that mob */
		if ( tmp2 && letter == 'M' )
		{
		    for ( ; tmp2; tmp2 = tmp2->next )
			if ( tmp2->command != 'E' && tmp2->command != 'G'
			&&   !(tmp2->command == 'B' && (tmp2->arg2 & BIT_RESET_TYPE_MASK) == BIT_RESET_MOBILE) )
			    break;
		}
		else
		/* skip over P, T, H, or B(object) for that obj */
		if ( tmp2 && letter == 'O' )
		{
		    for ( ; tmp2; tmp2 = tmp2->next )
			if ( tmp2->command != 'P' && tmp2->command != 'T'
			&&   tmp2->command != 'H'
			&&   !(tmp2->command == 'B' && (tmp2->arg2 & BIT_RESET_TYPE_MASK) == BIT_RESET_OBJECT) )
			    break;
		}
		if ( tmp2 )
		    INSERT( pReset, tmp2, tarea->first_reset, next, prev );
		else
		    LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
		return pReset;
	    case 'G':	case 'E':
		/* find the last mob */
		if ( (tmp=tarea->last_mob_reset) != NULL )
		{
		    /*
		     * See if there are any resets for this mob yet,
		     * put E before G and organize by vnum
		     */
		    if ( tmp->next )
		    {
			tmp = tmp->next;
			if ( tmp && tmp->command == 'E' )
			{
			    if ( letter == 'E' )
				for ( ; tmp && tmp->command == 'E' && tmp->arg1 < arg1; tmp = tmp->next );
			    else
				for ( ; tmp && tmp->command == 'E'; tmp = tmp->next );
			}
			else
			if ( tmp && tmp->command == 'G' && letter == 'G' )
			    for ( ; tmp && tmp->command == 'G' && tmp->arg1 < arg1; tmp = tmp->next );
			if ( tmp )
			    INSERT( pReset, tmp, tarea->first_reset, next, prev );
			else
			    LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
		    }
		    else
			LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
		    return pReset;
		}
		break;
	    case 'P':	case 'T':   case 'H':
		/* find the object in question */
		if ( ((letter == 'P' && arg3 == 0)
		||    (letter == 'T' && IS_SET(extra, TRAP_OBJ) && arg1 == 0)
		||    (letter == 'H' && arg1 == 0))
		&&    (tmp=tarea->last_obj_reset) != NULL )
		{
		    if ( (tmp=tmp->next) != NULL )
		      INSERT( pReset, tmp, tarea->first_reset, next, prev );
		    else
		      LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
		    return pReset;
		}

		for ( tmp = tarea->last_reset; tmp; tmp = tmp->prev )
		   if ( (tmp->command == 'O' || tmp->command == 'G'
		   ||    tmp->command == 'E' || tmp->command == 'P')
		   &&    tmp->arg1 == arg3 )
		   {
			/*
			 * See if there are any resets for this object yet,
			 * put P before H before T and organize by vnum
			 */
			if ( tmp->next )
			{
			    tmp = tmp->next;
			    if ( tmp && tmp->command == 'P' )
			    {
				if ( letter == 'P' && tmp->arg3 == arg3 )
				    for ( ; tmp && tmp->command == 'P' && tmp->arg3 == arg3 && tmp->arg1 < arg1; tmp = tmp->next );
				else
				if ( letter != 'T' )
				    for ( ; tmp && tmp->command == 'P' && tmp->arg3 == arg3; tmp = tmp->next );
			    }
			    else
			    if ( tmp && tmp->command == 'H' )
			    {
				if ( letter == 'H' && tmp->arg3 == arg3 )
				    for ( ; tmp && tmp->command == 'H' && tmp->arg3 == arg3 && tmp->arg1 < arg1; tmp = tmp->next );
				else
				if ( letter != 'H' )
				    for ( ; tmp && tmp->command == 'H' && tmp->arg3 == arg3; tmp = tmp->next );
			    }
			    else
			    if ( tmp && tmp->command == 'T' && letter == 'T' )
				for ( ; tmp && tmp->command == 'T' && tmp->arg3 == arg3 && tmp->arg1 < arg1; tmp = tmp->next );
			    if ( tmp )
				INSERT( pReset, tmp, tarea->first_reset, next, prev );
			    else
				LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
			}
			else
			    LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
			return pReset;
		   }
		break;
	}
	/* likely a bad reset if we get here... add it anyways */
    }
    LINK( pReset, tarea->first_reset, tarea->last_reset, next, prev );
    return pReset;
}
