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
*       		   Object manipulation module			   *
****************************************************************************/

#include <sys/types.h>
#include <cerrno>
#include <climits>
#include <vector>
#include <cstdlib>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mud.h"
#include "bet.h"

/*double sqrt( double x );*/

/*
 * External functions
 */
void	write_corpses	args( ( CHAR_DATA *ch, const std::string& name ) );
void    show_list_to_char  args( ( OBJ_DATA *list, CHAR_DATA *ch,
				bool fShort, bool fShowNothing ) );
/*
 * Local functions.
 */
void	get_obj		args( ( CHAR_DATA *ch, OBJ_DATA *obj,
			    OBJ_DATA *container ) );
bool	remove_obj	args( ( CHAR_DATA *ch, int iWear, bool fReplace ) );
void	wear_obj	args( ( CHAR_DATA *ch, OBJ_DATA *obj, bool fReplace, int wear_bit ) );


/*
 * how resistant an object is to damage				-Thoric
 */
sh_int get_obj_resistance( OBJ_DATA *obj )
{
    sh_int resist;

    resist = number_fuzzy(MAX_ITEM_IMPACT);

    /* magical items are more resistant */
    if ( IS_OBJ_STAT( obj, ITEM_MAGIC ) )
      resist += number_fuzzy(12);
    /* blessed objects should have a little bonus */
    if ( IS_OBJ_STAT( obj, ITEM_BLESS ) )
      resist += number_fuzzy(5);
    /* lets make store inventory pretty tough */
    if ( IS_OBJ_STAT( obj, ITEM_INVENTORY ) )
      resist += 20;

    /* okay... let's add some bonus/penalty for item level... */
    resist += (obj->level / 10);

    /* and lasty... take armor or weapon's condition into consideration */
    if (obj->item_type == ITEM_ARMOR || obj->item_type == ITEM_WEAPON)
      resist += (obj->value[0]);

    return URANGE(10, resist, 99);
}


static bool has_remaining_money( OBJ_DATA *start, CHAR_DATA *ch, bool fAll, const std::string& chk )
{
    for ( OBJ_DATA *tmp = start; tmp; tmp = tmp->next_content )
    {
        if ( tmp->item_type == ITEM_MONEY
        &&   (fAll || nifty_is_name( chk, tmp->name ))
        &&   can_see_obj( ch, tmp ) )
            return TRUE;
    }
    return FALSE;
}

void get_obj( CHAR_DATA *ch, OBJ_DATA *obj, OBJ_DATA *container )
{
    CLAN_DATA *clan;
    int weight;
    ROOM_INDEX_DATA *orig_room;

    if ( !ch || !obj || char_died(ch) || obj_extracted(obj) )
        return;

    if ( !CAN_WEAR(obj, ITEM_TAKE)
       && (ch->top_level < ch->game->get_sysdata()->level_getobjnotake )  )
    {
	send_to_char( "You can't take that.\n", ch );
	return;
    }

    if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE )
    &&  !can_take_proto( ch ) )
    {
	send_to_char( "A godly force prevents you from getting close to it.\n", ch );
	return;
    }

    if ( obj->item_type != ITEM_MONEY
    &&   ch->carry_number + get_obj_number( obj ) > can_carry_n( ch ) )
    {
	act( AT_PLAIN, "$d: you can't carry that many items.",
		ch, NULL, obj->name, TO_CHAR );
	return;
    }

    if ( IS_OBJ_STAT( obj, ITEM_COVERING ) )
      weight = obj->weight;
    else
      weight = get_obj_weight( obj );

	// Money weight shouldn't count - Samson/FUSS - DV added 3-14-26
	if( obj->item_type != ITEM_MONEY )
	{
		if( obj->in_obj )
		{
			OBJ_DATA *tobj = obj->in_obj;
//			int inobj = 1;
			bool checkweight = FALSE;

			/* need to make it check weight if its in a magic container */
			if( tobj->item_type == ITEM_CONTAINER && IS_OBJ_STAT( tobj, ITEM_MAGIC ) )
				checkweight = TRUE;

			while( tobj->in_obj )
			{
				tobj = tobj->in_obj;
//				inobj++;

				/* need to make it check weight if its in a magic container */
				if( tobj->item_type == ITEM_CONTAINER && IS_OBJ_STAT( tobj, ITEM_MAGIC ) )
				checkweight = TRUE;
			}

			/* need to check weight if not carried by ch or in a magic container. */
			if( !tobj->carried_by || tobj->carried_by != ch || checkweight )
			{
				if( ( ch->carry_weight + weight ) > can_carry_w( ch ) )
				{
				act( AT_PLAIN, "$d: you can't carry that much weight.", ch, NULL, obj->name, TO_CHAR );
				return;
				}
			}
		}
		else if( ( ch->carry_weight + weight ) > can_carry_w( ch ) )
		{
			act( AT_PLAIN, "$d: you can't carry that much weight.", ch, NULL, obj->name, TO_CHAR );
			return;
		}
	}
    orig_room = ch->in_room;
    if ( container )
    {
		act( AT_ACTION, IS_OBJ_STAT(container, ITEM_COVERING) ? 
			"You get $p from beneath $P." : "You get $p from $P",
			ch, obj, container, TO_CHAR );
		act( AT_ACTION, IS_OBJ_STAT(container, ITEM_COVERING) ?
			"$n gets $p from beneath $P." : "$n gets $p from $P",
			ch, obj, container, TO_ROOM );
		obj_from_obj( obj );
    }
    else
    {
	act( AT_ACTION, "You get $p.", ch, obj, container, TO_CHAR );
	act( AT_ACTION, "$n gets $p.", ch, obj, container, TO_ROOM );
	obj_from_room( obj );
    }

    /* Clan storeroom checks */
    if ( ch->in_room && BV_IS_SET(ch->in_room->room_flags, ROOM_CLANSTOREROOM) 
    && (!container || container->carried_by == NULL) )
	for ( clan = resolve_game_context(ch->game)->first_clan; clan; clan = clan->next )
	  if ( clan->storeroom == ch->in_room->vnum )
	    save_clan_storeroom(ch, clan);

    if ( obj->item_type != ITEM_CONTAINER )
      check_for_trap( ch, obj, TRAP_GET );
    if ( obj_extracted(obj) )
      return;
    if ( char_died(ch) )
    {
      if ( container && !obj_extracted(container) )
        obj_to_obj( obj, container );
      else if ( orig_room )
        obj_to_room( obj, orig_room );
      else
        extract_obj( obj );
      return;
    }

    if ( obj->item_type == ITEM_MONEY )
    {
      	ch->gold += obj->value[0] * obj->count;
      	extract_obj( obj );
      	return;
    }
    else
    {
	obj = obj_to_char( obj, ch );
    }

    if ( char_died(ch) || obj_extracted(obj) )
      return;
    oprog_get_trigger(ch, obj);
    return;
}


void do_get( CHAR_DATA *ch, char *argument )
{
    std::string arg1;
    std::string arg2;
	std::string argstr;
    OBJ_DATA *obj;
    OBJ_DATA *obj_next;
    OBJ_DATA *container;
    int number;
    bool found, foundowner = FALSE;
    CHAR_DATA *p, *p_prev;

    if ( !ch || !ch->in_room )
        return;

    argstr = one_argument( argument ? argument : "", arg1 );
    if ( is_number(arg1) )
    {
		number = strtoi(arg1);
		if ( number < 1 )
		{
			send_to_char( "That was easy...\n", ch );
			return;
		}
		argstr = one_argument( argstr, arg1 );
    }
    else
		number = 0;
    argstr = one_argument( argstr, arg2 );
    /* munch optional words */
    if ( !str_cmp( arg2, "from" ) && !argstr.empty() )
		argstr = one_argument( argstr, arg2 );

    /* Get type. */
    if ( arg1.empty() )
    {
	send_to_char( "Get what?\n", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( ch->in_room && BV_IS_SET(ch->in_room->room_flags, ROOM_PLR_HOME) && get_trust(ch) < LEVEL_SUB_IMPLEM )
    {
      if ( !ch->plr_home || ch->plr_home->vnum != ch->in_room->vnum )
      {
	for (p = resolve_game_context(ch->game)->last_char; p ; p = p_prev )
	{
		p_prev = p->prev;  /* TRI */
		if ( p->plr_home && p->plr_home->vnum == ch->in_room->vnum )
		  foundowner = TRUE;
        }
        if ( !foundowner )
        {
	  send_to_char( "You can not do that here.\n", ch );
	  return;
    	}
       }
     }


    if ( arg2.empty() )
    {
	if ( number <= 1 && str_cmp( arg1, "all" ) && str_prefix( "all.", arg1 ) )
	{
	    /* 'get obj' */
	    obj = get_obj_list( ch, arg1, ch->in_room->first_content );
	    if ( !obj )
	    {
		act( AT_PLAIN, "I see no $T here.", ch, NULL, arg1, TO_CHAR );
		return;
	    }
            
	    separate_obj(obj);
	    get_obj( ch, obj, NULL );
	    if ( char_died(ch) )
		return;
	    if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_GET ) )
	    {
		save_char_obj( ch );
	    	if( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_PLR_HOME ) ) 
	    	  save_home (ch );
    		if ( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_CLANSTOREROOM ) )
    		  save_storeroom( ch->in_room );
   	    }
	}
	else
	{
	    int cnt = 0;
	    bool fAll;
	    std::string chk;

	    if ( BV_IS_SET( ch->in_room->room_flags, ROOM_DONATION ) )
	    {
		send_to_char( "The gods frown upon such a display of greed!\n", ch );
		return;
	    }
	    if ( !str_cmp(arg1, "all") )
		fAll = TRUE;
	    else
		fAll = FALSE;
	    if ( number > 1 )
			chk = arg1;
	    else
		{
			if ( !str_prefix( "all.", arg1 ) )
				if ( arg1.length() > 4 )
					chk = arg1.substr(4);
				else
					chk = "";
			else if ( !str_cmp( arg1, "all" ) )
				chk = arg2;
			// I can't believe Smaug actually got away with the below line.  Cause that's total BS - DV 4-10-26
            //chk = &arg1[4];
		}
	    /* 'get all' or 'get all.obj' */
	    found = FALSE;
	    {
		bool carry_limited = (ch->carry_number >= can_carry_n( ch ) || ch->carry_weight >= can_carry_w( ch ));
		bool warned_limit = FALSE;
		for ( obj = ch->in_room->first_content; obj; obj = obj_next )
		{
		    obj_next = obj->next_content;
		    if ( ( fAll || nifty_is_name( chk, obj->name ) )
		    &&   can_see_obj( ch, obj ) )
		    {
			if ( carry_limited && warned_limit && obj->item_type != ITEM_MONEY )
			{
			    if ( obj_next && (obj_extracted(obj_next) || obj_next->in_room != ch->in_room) )
				break;
			    continue;
			}
			ROOM_INDEX_DATA *cur_room = ch->in_room;
			found = TRUE;
			if ( number && (cnt + obj->count) > number )
			    split_obj( obj, number - cnt );
			int attempt_cnt = obj->count;
			get_obj( ch, obj, NULL );
			if ( char_died(ch) )
			    return;
			bool picked_up = ( obj_extracted(obj) || obj->carried_by == ch || obj->in_room != cur_room );
			if ( picked_up )
			    cnt += attempt_cnt;
			carry_limited = (ch->carry_number >= can_carry_n( ch ) || ch->carry_weight >= can_carry_w( ch ));
			if ( carry_limited && obj->item_type != ITEM_MONEY && !picked_up )
			    warned_limit = TRUE;
			bool next_invalid = ( obj_next && (obj_extracted(obj_next) || obj_next->in_room != cur_room) );
			if ( (number && cnt >= number)
			||   (carry_limited && (next_invalid || !has_remaining_money( obj_next, ch, fAll, chk ))) )
			{
			    if ( BV_IS_SET(ch->game->get_sysdata()->save_flags, SV_GET) )
			    {
				save_char_obj( ch );
				if( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_PLR_HOME ) )
				    save_home (ch );
				if ( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_CLANSTOREROOM ) )
				    save_storeroom( ch->in_room );
			    }
			    return;
			}
			if ( next_invalid )
			    break;
		    }
		}
	    }

	    if ( !found )
	    {
		if ( fAll )
		  send_to_char( "I see nothing here.\n", ch );
		else
		  act( AT_PLAIN, "I see no $T here.", ch, NULL, chk, TO_CHAR );
	    }
	    else
	    if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_GET ) )
	    {
		save_char_obj( ch );
	    	if( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_PLR_HOME ) ) 
	    	  save_home (ch );
    		if ( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_CLANSTOREROOM ) )
    		  save_storeroom( ch->in_room );
   	    }
	}
    }
    else
    {
	/* 'get ... container' */
	if ( !str_cmp( arg2, "all" ) || !str_prefix( "all.", arg2 ) )
	{
	    send_to_char( "You can't do that.\n", ch );
	    return;
	}

	if ( ( container = get_obj_here( ch, arg2 ) ) == NULL )
	{
	    act( AT_PLAIN, "I see no $T here.", ch, NULL, arg2, TO_CHAR );
	    return;
	}

	switch ( container->item_type )
	{
	default:
	    if ( !IS_OBJ_STAT( container, ITEM_COVERING ) )
	    {
		send_to_char( "That's not a container.\n", ch );
		return;
	    }
	    if ( ch->carry_weight + container->weight > can_carry_w( ch ) )
	    {
		send_to_char( "It's too heavy for you to lift.\n", ch );
		return;
	    }
	    break;

	case ITEM_CONTAINER:
	case ITEM_DROID_CORPSE:
	case ITEM_CORPSE_PC:
	case ITEM_CORPSE_NPC:
	    break;
	}

	if ( !IS_OBJ_STAT(container, ITEM_COVERING )
	&&    IS_SET(container->value[1], CONT_CLOSED) )
	{
	    act( AT_PLAIN, "The $d is closed.", ch, NULL, container->name, TO_CHAR );
	    return;
	}

	if ( number <= 1 && str_cmp( arg1, "all" ) && str_prefix( "all.", arg1 ) )
	{
	    /* 'get obj container' */
	    obj = get_obj_list( ch, arg1, container->first_content );
	    if ( !obj )
	    {
			act( AT_PLAIN, IS_OBJ_STAT(container, ITEM_COVERING) ?
            "I see nothing like that beneath the $T." : "I see nothing like that in the $T.", ch, NULL, container->short_descr, TO_CHAR );
			return;
	    }
	    separate_obj(obj);
	    get_obj( ch, obj, container );

	    if ( !char_died(ch) && !obj_extracted(container) )
	      check_for_trap( ch, container, TRAP_GET );
	    if ( char_died(ch) )
	      return;
	    if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_GET ) )
	    {
		save_char_obj( ch );
	    	if( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_PLR_HOME ) ) 
	    	  save_home (ch );
    		if ( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_CLANSTOREROOM ) )
    		  save_storeroom( ch->in_room );
   	    }
	}
	else
	{
	    int cnt = 0;
	    bool fAll;
	    std::string chk;

	    /* 'get all container' or 'get all.obj container' */
	    if ( IS_OBJ_STAT( container, ITEM_DONATION ) )
	    {
		send_to_char( "The gods frown upon such an act of greed!\n", ch );
		return;
	    }
	    if ( !str_cmp(arg1, "all") )
		fAll = TRUE;
	    else
		fAll = FALSE;
	    if ( number > 1 )
			chk = arg1;
	    else
		{
			if ( !str_prefix( "all.", arg1 ) )
				if ( arg1.length() > 4 )
					chk = arg1.substr(4);
				else
					chk = "";
			else if ( !str_cmp( arg1, "all" ) )
				chk = arg2;
		}
	    found = FALSE;
	    {
		bool carry_limited = (ch->carry_number >= can_carry_n( ch ) || ch->carry_weight >= can_carry_w( ch ));
		bool warned_limit = FALSE;
		for ( obj = container->first_content; obj; obj = obj_next )
		{
			obj_next = obj->next_content;
			if ( ( fAll || nifty_is_name( chk, obj->name ) )
			&&   can_see_obj( ch, obj ) )
			{
				if ( carry_limited && warned_limit && obj->item_type != ITEM_MONEY )
				{
					if ( obj_next && (obj_extracted(obj_next) || obj_next->in_obj != container) )
						break;
					continue;
				}
				found = TRUE;
				if ( number && (cnt + obj->count) > number )
					split_obj( obj, number - cnt );
				int attempt_cnt = obj->count;
				get_obj( ch, obj, container );
				if ( char_died(ch) )
					return;
				bool picked_up = ( obj_extracted(obj) || obj->carried_by == ch || obj->in_obj != container );
				if ( picked_up )
					cnt += attempt_cnt;
				if ( obj_extracted(container) )
					return;
				carry_limited = (ch->carry_number >= can_carry_n( ch ) || ch->carry_weight >= can_carry_w( ch ));
				if ( carry_limited && obj->item_type != ITEM_MONEY && !picked_up )
					warned_limit = TRUE;
				bool next_invalid = ( obj_next && (obj_extracted(obj_next) || obj_next->in_obj != container) );
				if ( (number && cnt >= number)
				||   (carry_limited && (next_invalid || !has_remaining_money( obj_next, ch, fAll, chk ))) )
				{
					if( container->item_type == ITEM_CORPSE_PC
					&&  container->short_descr
					&&  strlen(container->short_descr) >= 14 )
						write_corpses( NULL, container->short_descr + 14 );
					if( found && BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_GET ) )
						save_char_obj( ch );
					return;
				}
				if ( next_invalid )
					break;
			}
		}
	    }

	    if ( !found )
	    {
			if ( fAll )
			act( AT_PLAIN, IS_OBJ_STAT(container, ITEM_COVERING) ?
				"I see nothing beneath the $T." : "I see nothing in the $T.", ch, NULL, container->short_descr, TO_CHAR );
			else
			act( AT_PLAIN, IS_OBJ_STAT(container, ITEM_COVERING) ?
				"I see nothing like that beneath the $T." :
				"I see nothing like that in the $T.", ch, NULL, container->short_descr, TO_CHAR );
	    }
	    else if ( !obj_extracted(container) )
	      check_for_trap( ch, container, TRAP_GET );
	    if ( char_died(ch) )
		return;
	    if ( found && BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_GET ) )
	    {
		save_char_obj( ch );
	    	if( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_PLR_HOME ) ) 
	    	  save_home (ch );
    		if ( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_CLANSTOREROOM ) )
    		  save_storeroom( ch->in_room );
   	    }
	}
    }
    return;
}



void do_put( CHAR_DATA *ch, char *argument )
{
    std::string arg1;
    std::string arg2;
	std::string argstr;
    OBJ_DATA *container;
    OBJ_DATA *obj;
    OBJ_DATA *obj_next;
    CLAN_DATA *clan;
    sh_int	count;
    int		number;
    bool	save_char = FALSE;

    if ( !ch || !ch->in_room )
	return;

    argstr = one_argument( argument ? argument : "", arg1 );
    if ( is_number(arg1) )
    {
	number = strtoi(arg1);
	if ( number < 1 )
	{
	    send_to_char( "That was easy...\n", ch );
	    return;
	}
	argstr = one_argument( argstr, arg1 );
    }
    else
	number = 0;
    argstr = one_argument( argstr, arg2 );
    /* munch optional words */
    if ( (!str_cmp(arg2, "into") || !str_cmp(arg2, "inside") || !str_cmp(arg2, "in"))
    &&   !argstr.empty() )
	argstr = one_argument( argstr, arg2 );

    if ( arg1.empty() || arg2.empty() )
    {
	send_to_char( "Put what in what?\n", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( !str_cmp( arg2, "all" ) || !str_prefix( "all.", arg2 ) )
    {
	send_to_char( "You can't do that.\n", ch );
	return;
    }

    if ( ( container = get_obj_here( ch, arg2 ) ) == NULL )
    {
	act( AT_PLAIN, "I see no $T here.", ch, NULL, arg2, TO_CHAR );
	return;
    }

    if ( !container->carried_by && BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_PUT ) )
	save_char = TRUE;

    if ( IS_OBJ_STAT(container, ITEM_COVERING) )
    {
	if ( ch->carry_weight + container->weight > can_carry_w( ch ) )
	{
	    send_to_char( "It's too heavy for you to lift.\n", ch );
	    return;
	}
    }
    else
    {
	if ( container->item_type != ITEM_CONTAINER )
	{
	    send_to_char( "That's not a container.\n", ch );
	    return;
	}

	if ( IS_SET(container->value[1], CONT_CLOSED) )
	{
	    act( AT_PLAIN, "The $d is closed.", ch, NULL, container->name, TO_CHAR );
	    return;
	}
    }

    if ( number <= 1 && str_cmp( arg1, "all" ) && str_prefix( "all.", arg1 ) )
    {
	/* 'put obj container' */
	if ( ( obj = get_obj_carry( ch, arg1 ) ) == NULL )
	{
	    send_to_char( "You do not have that item.\n", ch );
	    return;
	}

	if ( obj == container )
	{
	    send_to_char( "You can't fold it into itself.\n", ch );
	    return;
	}

	if ( !can_drop_obj( ch, obj ) )
	{
	    send_to_char( "You can't let go of it.\n", ch );
	    return;
	}

	if ( (IS_OBJ_STAT(container, ITEM_COVERING)
	&&   (get_obj_weight( obj ) / obj->count)
	  > ((get_obj_weight( container ) / container->count)
	  -   container->weight)) )
	{
	    send_to_char( "It won't fit under there.\n", ch );
	    return;
	}

	if ( (get_obj_weight( obj ) / obj->count)
	   + (get_obj_weight( container ) / container->count)
	   >  container->value[0] )
	{
	    send_to_char( "It won't fit.\n", ch );
	    return;
	}

	separate_obj(obj);
	separate_obj(container);
	obj_from_char( obj );
	obj = obj_to_obj( obj, container );
	check_for_trap ( ch, container, TRAP_PUT );
	if ( char_died(ch) )
	  return;
	if ( !obj_extracted(obj) && !obj_extracted(container) )
	{
	  count = obj->count;
	  obj->count = 1;
 	  act( AT_ACTION, IS_OBJ_STAT( container, ITEM_COVERING )
 		? "$n hides $p beneath $P." : "$n puts $p in $P.",
		ch, obj, container, TO_ROOM );
	  act( AT_ACTION, IS_OBJ_STAT( container, ITEM_COVERING )
		? "You hide $p beneath $P." : "You put $p in $P.",
		ch, obj, container, TO_CHAR );
	  obj->count = count;
	}

	if ( save_char )
	    {
		save_char_obj( ch );
	    	if( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_PLR_HOME ) ) 
	    	  save_home (ch );
    		if ( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_CLANSTOREROOM ) )
    		  save_storeroom( ch->in_room );
   	    }
	/* Clan storeroom check */
	if ( !obj_extracted(container)
	&&   ch->in_room
	&&   BV_IS_SET(ch->in_room->room_flags, ROOM_CLANSTOREROOM) 
	&&   container->carried_by == NULL)
	   for ( clan = resolve_game_context(ch->game)->first_clan; clan; clan = clan->next )
	      if ( clan->storeroom == ch->in_room->vnum )
		save_clan_storeroom(ch, clan);
    }
    else
    {
	bool found = FALSE;
	int cnt = 0;
	bool fAll;
	std::string chk;

	if ( !str_cmp(arg1, "all") )
	    fAll = TRUE;
	else
	    fAll = FALSE;
	if ( number > 1 )
	    chk = arg1;
	else
	{
		if ( !str_prefix( "all.", arg1 ) )
			if ( arg1.length() > 4 )
				chk = arg1.substr(4);
			else
				chk = "";
		else if ( !str_cmp( arg1, "all" ) )
			chk = arg2;
	}

	separate_obj(container);
	/* 'put all container' or 'put all.obj container' */
	for ( obj = ch->first_carrying; obj; obj = obj_next )
	{
	    obj_next = obj->next_content;

	    if ( ( fAll || nifty_is_name( chk, obj->name ) )
	    &&   can_see_obj( ch, obj )
	    &&   obj->wear_loc == WEAR_NONE
	    &&   obj != container
	    &&   can_drop_obj( ch, obj ) )
	    {
		int put_count = (number && (cnt + obj->count) > number) ? (number - cnt) : obj->count;
		int item_weight = (obj->count > 0 && put_count < obj->count)
		    ? (get_obj_weight( obj ) * put_count) / obj->count
		    : get_obj_weight( obj );
		if ( item_weight + get_obj_weight( container ) > container->value[0] )
		    continue;

		if ( number && (cnt + obj->count) > number )
		    split_obj( obj, number - cnt );
		cnt += obj->count;
		obj_from_char( obj );
		act( AT_ACTION, "$n puts $p in $P.", ch, obj, container, TO_ROOM );
		act( AT_ACTION, "You put $p in $P.", ch, obj, container, TO_CHAR );
		obj = obj_to_obj( obj, container );
		found = TRUE;

		check_for_trap( ch, container, TRAP_PUT );
		if ( char_died(ch) || obj_extracted(container) )
		  return;
		if ( number && cnt >= number )
		  break;
		if ( obj_next && (obj_extracted(obj_next) || obj_next->carried_by != ch) )
		  break;
	    }
	}

	/*
	 * Don't bother to save anything if nothing was dropped   -Thoric
	 */
	if ( !found )
	{
	    if ( fAll )
	      act( AT_PLAIN, "You are not carrying anything.",
		    ch, NULL, NULL, TO_CHAR );
	    else
	      act( AT_PLAIN, "You are not carrying any $T.",
		    ch, NULL, chk, TO_CHAR );
	    return;
	}

	if ( save_char )
	    {
		save_char_obj( ch );
	    	if( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_PLR_HOME ) ) 
	    	  save_home (ch );
    		if ( ch->in_room && BV_IS_SET( ch->in_room->room_flags, ROOM_CLANSTOREROOM ) )
    		  save_storeroom( ch->in_room );
   	    }
	/* Clan storeroom check */
        if ( !obj_extracted(container)
	&& ch->in_room
	&& BV_IS_SET(ch->in_room->room_flags, ROOM_CLANSTOREROOM) 
	&& container->carried_by == NULL )
	  for ( clan = resolve_game_context(ch->game)->first_clan; clan; clan = clan->next )
	     if ( clan->storeroom == ch->in_room->vnum )
        	save_clan_storeroom(ch, clan);
    }

    return;
}


void do_drop( CHAR_DATA *ch, char *argument )
{
    std::string arg;
	std::string argstr;
    OBJ_DATA *obj;
    OBJ_DATA *obj_next;
    bool found;
    CLAN_DATA *clan;
    int number;

    argstr = one_argument( argument, arg );
    if ( is_number(arg) )
    {
        errno = 0;
        const long parsed = strtol(arg.c_str(), nullptr, 10);
        if ( errno == ERANGE || parsed < 1 || parsed > INT_MAX )
	{
	    send_to_char( "That was easy...\n", ch );
	    return;
	}
        number = static_cast<int>(parsed);
	argstr = one_argument( argstr, arg );
    }
    else
	number = 0;

    if ( arg.empty() )
    {
	send_to_char( "Drop what?\n", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( BV_IS_SET( ch->in_room->room_flags, ROOM_NODROP )
    ||   ( !IS_NPC(ch) && BV_IS_SET( ch->act, PLR_LITTERBUG )) )
    {
       set_char_color( AT_MAGIC, ch );
       send_to_char( "A magical force stops you!\n", ch );
       set_char_color( AT_TELL, ch );
       send_to_char( "Someone tells you, 'No littering here!'\n", ch );
       return;
    }

    if ( number > 0 )
    {
	/* 'drop NNNN coins' */

	if ( !str_cmp( arg, "credits" ) || !str_cmp( arg, "credit" ) )
	{
	    if ( ch->gold < number )
	    {
		send_to_char( "You haven't got that many credits.\n", ch );
		return;
	    }

            int total = number;
            std::vector<OBJ_DATA *> piles;
            for ( obj = ch->in_room->first_content; obj; obj = obj->next_content )
            {
                int unit_value;
                switch ( obj->pIndexData->vnum )
                {
                case OBJ_VNUM_MONEY_ONE:
                    unit_value = 1;
                    break;
                case OBJ_VNUM_MONEY_SOME:
                    unit_value = obj->value[0];
                    break;
                default:
                    continue;
                }
                const long long value = static_cast<long long>(unit_value) * obj->count;
                if ( value <= 0 || value > INT_MAX - total )
                    continue;
                total += static_cast<int>(value);
                piles.push_back(obj);
            }

            OBJ_DATA *money = create_money(total);
            if ( !money )
            {
                send_to_char("You cannot drop your credits here.\n", ch);
                return;
            }
            ch->gold -= number;
            for ( OBJ_DATA *pile : piles )
                extract_obj(pile);

            act(AT_ACTION, "$n drops some credits.", ch, NULL, NULL, TO_ROOM);
            obj_to_room(money, ch->in_room);
	    send_to_char( "OK.\n", ch );
	    if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_DROP ) )
	    {
		save_char_obj( ch );
	    	if( BV_IS_SET( ch->in_room->room_flags, ROOM_PLR_HOME ) ) 
	    	  save_home (ch );
    		if ( BV_IS_SET( ch->in_room->room_flags, ROOM_CLANSTOREROOM ) )
    		  save_storeroom( ch->in_room );
   	    }
	    return;
	}
    }

    ROOM_INDEX_DATA *drop_room = ch->in_room;
    if ( number <= 1 && str_cmp( arg, "all" ) && str_prefix( "all.", arg ) )
    {
	/* 'drop obj' */
	if ( ( obj = get_obj_carry( ch, arg ) ) == NULL )
	{
	    send_to_char( "You do not have that item.\n", ch );
	    return;
	}

	if ( !can_drop_obj( ch, obj ) )
	{
	    send_to_char( "You can't let go of it.\n", ch );
	    return;
	}

	separate_obj( obj );
	act( AT_ACTION, "$n drops $p.", ch, obj, NULL, TO_ROOM );
	act( AT_ACTION, "You drop $p.", ch, obj, NULL, TO_CHAR );

	obj_from_char( obj );
	obj = obj_to_room( obj, ch->in_room );
	if ( !obj_extracted(obj) )
	    oprog_drop_trigger ( ch, obj );   /* mudprogs */

        if ( char_died(ch) )
          return;

	/* Clan storeroom saving */
	if ( ch->in_room == drop_room && BV_IS_SET(drop_room->room_flags, ROOM_CLANSTOREROOM) )
	   for ( clan = resolve_game_context(ch->game)->first_clan; clan; clan = clan->next )
 	      if ( clan->storeroom == ch->in_room->vnum )
		save_clan_storeroom(ch, clan);
    }
    else
    {
	int cnt = 0;
	std::string chk;
	bool fAll;

	if ( !str_cmp(arg, "all") )
	    fAll = TRUE;
	else
	    fAll = FALSE;
	if ( number > 1 )
	    chk = arg;
	else
	{
		if ( !str_prefix( "all.", arg ) )
			if ( arg.length() > 4 )
				chk = arg.substr(4);
			else
				chk = "";
		else if ( !str_cmp( arg, "all" ) )
			one_argument(argstr, chk);
	}
	/* 'drop all' or 'drop all.obj' */
	if ( BV_IS_SET( ch->in_room->room_flags, ROOM_NODROPALL ) )
	{
	    send_to_char( "You can't seem to do that here...\n", ch );
	    return;
	}
	found = FALSE;
	for ( obj = ch->first_carrying; obj; obj = obj_next )
	{
	    obj_next = obj->next_content;

	    if ( (fAll || nifty_is_name( chk, obj->name ) )
	    &&   can_see_obj( ch, obj )
	    &&   obj->wear_loc == WEAR_NONE
	    &&   can_drop_obj( ch, obj ) )
	    {
		found = TRUE;
		if ( obj->pIndexData->progtypes & DROP_PROG && obj->count > 1 ) 
		{
		   ++cnt;
		   separate_obj( obj );
		   obj_from_char( obj );
		   if ( !obj_next )
		     obj_next = ch->first_carrying;
		}
		else
		{
		   if ( number && (cnt + obj->count) > number )
		     split_obj( obj, number - cnt );
		   cnt += obj->count;
		   obj_from_char( obj );
		}
		act( AT_ACTION, "$n drops $p.", ch, obj, NULL, TO_ROOM );
		act( AT_ACTION, "You drop $p.", ch, obj, NULL, TO_CHAR );
		obj = obj_to_room( obj, ch->in_room );
		if ( !obj_extracted(obj) )
		    oprog_drop_trigger( ch, obj );		/* mudprogs */
                if ( char_died(ch) )
                    return;
                if ( ch->in_room != drop_room || (obj_next &&
                     (obj_extracted(obj_next) || obj_next->carried_by != ch)) )
                    break;
		if ( number && cnt >= number )
		    break;
	    }
	}

        if ( ch->in_room == drop_room && BV_IS_SET(drop_room->room_flags, ROOM_CLANSTOREROOM) )
	   for ( clan = resolve_game_context(ch->game)->first_clan; clan; clan = clan->next )
 	      if ( clan->storeroom == ch->in_room->vnum )
		save_clan_storeroom(ch, clan);
	
	if ( !found )
	{
	    if ( fAll )
	      act( AT_PLAIN, "You are not carrying anything.",
		    ch, NULL, NULL, TO_CHAR );
	    else
	      act( AT_PLAIN, "You are not carrying any $T.",
		    ch, NULL, chk, TO_CHAR );
	}
    }
    if ( BV_IS_SET(ch->game->get_sysdata()->save_flags, SV_DROP) )
    {
        save_char_obj(ch);
        if ( ch->in_room == drop_room && BV_IS_SET(drop_room->room_flags, ROOM_PLR_HOME) )
            save_home(ch);
        if ( BV_IS_SET(drop_room->room_flags, ROOM_CLANSTOREROOM) )
            save_storeroom(drop_room);
    }
    return;
}



namespace
{
constexpr int HARLEF_PACKAGE_VNUM = 10210;
constexpr int RIIICE_REPRESENTATIVE_VNUM = 10248;
constexpr int HARLEF_VNUM = 613;
constexpr int HARLEF_CREDITS = 5000;
constexpr int HARLEF_XP = 100000;
constexpr int HARLEF_ABILITY = LEADERSHIP_ABILITY;

bool carries_harlef_package( const OBJ_DATA *item )
{
    for ( ; item; item = item->next_content )
    {
        if ( item->pIndexData && item->pIndexData->vnum == HARLEF_PACKAGE_VNUM )
            return true;
        if ( carries_harlef_package( item->first_content ) )
            return true;
    }
    return false;
}

void complete_harlef_delivery( CHAR_DATA *player, OBJ_DATA *package )
{
    if ( !player->pcdata || NOT_AUTHED( player ) )
    {
        send_to_char( "Captain Harlef says 'Come back when your character is authorized.'\n", player );
        return;
    }

    if ( !package->pIndexData || package->pIndexData->vnum != HARLEF_PACKAGE_VNUM
         || package->first_content )
    {
        send_to_char( "Captain Harlef says 'I only accept the package from Riiice Service.'\n", player );
        return;
    }

    if ( player->gold > INT_MAX - HARLEF_CREDITS
         || player->experience[HARLEF_ABILITY] > LONG_MAX - HARLEF_XP )
    {
        send_to_char( "Captain Harlef says 'You cannot receive the payment right now. Keep the package for now.'\n", player );
        return;
    }

    separate_obj( package );
    extract_obj( package );
    player->gold += HARLEF_CREDITS;
    const long previous_xp = player->experience[HARLEF_ABILITY];
    const int leadership_limit = exp_level( max_level( player, HARLEF_ABILITY ) + 1 ) - 1;
    if ( previous_xp < leadership_limit )
        gain_exp( player, HARLEF_XP, HARLEF_ABILITY );
    const long earned_xp = player->experience[HARLEF_ABILITY] - previous_xp;
    send_to_char( "Captain Harlef accepts the package and pays you 5000 credits.\n", player );
    if ( earned_xp > 0 )
        ch_printf( player, "You gain %ld %s experience.\n", earned_xp, ability_name[HARLEF_ABILITY] );
    if ( earned_xp < HARLEF_XP )
        send_to_char( "Your leadership experience is capped at your current maximum.\n", player );

    if ( BV_IS_SET( player->game->get_sysdata()->save_flags, SV_GIVE ) )
        save_char_obj( player );
}
}

void do_mpcourier( CHAR_DATA *representative, char *argument )
{
    if ( !representative || !IS_NPC( representative ) || representative->desc || !representative->in_room
         || !representative->pIndexData || representative->pIndexData->vnum != RIIICE_REPRESENTATIVE_VNUM
         || IS_AFFECTED( representative, AFF_CHARM ) )
    {
        if ( representative )
            send_to_char( "Huh?\n", representative );
        return;
    }

    CHAR_DATA *player = representative->in_room->first_person;
    for ( ; player; player = player->next_in_room )
        if ( !IS_NPC( player ) && player->name && !str_cmp( player->name, argument ) )
            break;
    if ( !player )
        return;

    if ( !player->pcdata || NOT_AUTHED( player ) )
    {
        send_to_char( "The Riiice representative says 'Come back when your character is authorized.'\n", player );
        return;
    }

    if ( carries_harlef_package( player->first_carrying ) )
    {
        send_to_char( "The Riiice representative says 'You already have a delivery for Captain Harlef.'\n", player );
        return;
    }

    OBJ_INDEX_DATA *prototype = get_obj_index( HARLEF_PACKAGE_VNUM );
    if ( !prototype )
    {
        send_to_char( "The Riiice representative says 'I have no package for you right now.'\n", player );
        return;
    }

    if ( player->carry_number >= can_carry_n( player )
         || prototype->weight > can_carry_w( player ) - player->carry_weight )
    {
        send_to_char( "The Riiice representative says 'Make room for the package and then accept the delivery.'\n", player );
        return;
    }

    OBJ_DATA *package = create_object( prototype, 1 );
    BV_SET_BIT( package->objflags, ITEM_NODROP );
    BV_SET_BIT( package->objflags, ITEM_DEATHROT );
    obj_to_char( package, player );
    send_to_char( "The Riiice representative hands you a package for Captain Harlef.\n", player );

    if ( BV_IS_SET( player->game->get_sysdata()->save_flags, SV_GIVE ) )
        save_char_obj( player );
}

void do_give( CHAR_DATA *ch, char *argument )
{
    std::string arg1;
    std::string arg2;
	std::string	buf;
    CHAR_DATA *victim;
    OBJ_DATA  *obj;
    std::string argstr;

    argstr = one_argument( argument, arg1 );
    argstr = one_argument( argstr, arg2 );
    if ( !str_cmp( arg2, "to" ) && !argstr.empty() )
	argstr = one_argument( argstr, arg2 );

    if ( arg1.empty() || arg2.empty() )
    {
	send_to_char( "Give what to whom?\n", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( is_number( arg1 ) )
    {
	/* 'give NNNN coins victim' */
	errno = 0;
	const long parsed = strtol(arg1.c_str(), nullptr, 10);
	if ( errno == ERANGE || parsed <= 0 || parsed > INT_MAX
	|| ( str_cmp( arg2, "credits" ) && str_cmp( arg2, "credit" ) ) )
	{
	    send_to_char( "Sorry, you can't do that.\n", ch );
	    return;
	}

	argstr = one_argument( argstr, arg2 );
	if ( !str_cmp( arg2, "to" ) && !argstr.empty() )
	  argstr = one_argument( argstr, arg2 );
	if ( arg2.empty() )
	{
	    send_to_char( "Give what to whom?\n", ch );
	    return;
	}

	if ( ( victim = get_char_room( ch, arg2 ) ) == NULL )
	{
	    send_to_char( "They aren't here.\n", ch );
	    return;
	}

	const int amount = static_cast<int>(parsed);
	if ( ch->gold < amount )
	{
	    send_to_char( "Very generous of you, but you haven't got that many credits.\n", ch );
	    return;
	}

        if ( victim != ch && victim->gold > INT_MAX - amount )
        {
            send_to_char("They cannot carry that many credits.\n", ch);
            return;
        }

	ch->gold     -= amount;
	victim->gold += amount;
        buf += "$n gives you ";
        buf += str_printf("%s", arg1.c_str());
        buf += str_printf("%s", (amount > 1) ? " credits." : " credit.");

	act( AT_ACTION, buf, ch, NULL, victim, TO_VICT    );
	act( AT_ACTION, "$n gives $N some credits.",  ch, NULL, victim, TO_NOTVICT );
	act( AT_ACTION, "You give $N some credits.",  ch, NULL, victim, TO_CHAR    );
	send_to_char( "OK.\n", ch );
	mprog_bribe_trigger( victim, ch, amount );
	if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_GIVE ) && !char_died(ch) )
	  save_char_obj(ch);
	if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_RECEIVE ) && !char_died(victim) )
	  save_char_obj(victim);
	return;
    }

    if ( ( obj = get_obj_carry( ch, arg1 ) ) == NULL )
    {
	send_to_char( "You do not have that item.\n", ch );
	return;
    }

    if ( obj->wear_loc != WEAR_NONE )
    {
	send_to_char( "You must remove it first.\n", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg2 ) ) == NULL )
    {
	send_to_char( "They aren't here.\n", ch );
	return;
    }

    if ( !IS_NPC( ch ) && IS_NPC( victim ) && victim->pIndexData
         && victim->pIndexData->vnum == HARLEF_VNUM )
    {
        complete_harlef_delivery( ch, obj );
        return;
    }

    if ( !can_drop_obj( ch, obj ) )
    {
	send_to_char( "You can't let go of it.\n", ch );
	return;
    }

    if ( victim->carry_number + (get_obj_number(obj)/obj->count) > can_carry_n( victim ) )
    {
	act( AT_PLAIN, "$N has $S hands full.", ch, NULL, victim, TO_CHAR );
	return;
    }

    if ( victim->carry_weight + (get_obj_weight(obj)/obj->count) > can_carry_w( victim ) )
    {
	act( AT_PLAIN, "$N can't carry that much weight.", ch, NULL, victim, TO_CHAR );
	return;
    }

    if ( !can_see_obj( victim, obj ) )
    {
	act( AT_PLAIN, "$N can't see it.", ch, NULL, victim, TO_CHAR );
	return;
    }
    
    if ( IS_NPC(victim) && victim->owner && str_cmp( ch->name, victim->owner ) )
    {
        send_to_char("This isnt your vendor!\n", ch);
        return;
    }

    if (IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) && !can_take_proto( victim ) )
    {
	act( AT_PLAIN, "You cannot give that to $N!", ch, NULL, victim, TO_CHAR );
	return;
    }

    separate_obj( obj );
    obj_from_char( obj );
    act( AT_ACTION, "$n gives $p to $N.", ch, obj, victim, TO_NOTVICT );
    act( AT_ACTION, "$n gives you $p.",   ch, obj, victim, TO_VICT    );
    act( AT_ACTION, "You give $p to $N.", ch, obj, victim, TO_CHAR    );
    obj = obj_to_char( obj, victim );
                              
    mprog_give_trigger( victim, ch, obj );
    if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_GIVE ) && !char_died(ch) )
	save_char_obj(ch);
    if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_RECEIVE ) && !char_died(victim) )
	save_char_obj(victim);
    return;
}

/*
 * Damage an object.						-Thoric
 * Affect player's AC if necessary.
 * Make object into scraps if necessary.
 * Send message about damaged object.
 */
obj_ret damage_obj( OBJ_DATA *obj )
{
    CHAR_DATA *ch;
    obj_ret objcode;

    ch = obj->carried_by;
    objcode = rNONE;

    if (ch && ch->in_room && BV_IS_SET(ch->in_room->room_flags,ROOM_ARENA))
      return objcode;
      
    separate_obj( obj );
    if ( ch )
      act( AT_OBJECT, "($p gets damaged)", ch, obj, NULL, TO_CHAR );
    else
    if ( obj->in_room && ( ch = obj->in_room->first_person ) != NULL )
    {
	act( AT_OBJECT, "($p gets damaged)", ch, obj, NULL, TO_ROOM );
	act( AT_OBJECT, "($p gets damaged)", ch, obj, NULL, TO_CHAR );
	ch = NULL;
    }

    oprog_damage_trigger(ch, obj);
    if ( obj_extracted(obj) )
      return global_objcode;

    switch( obj->item_type )
    {
	default:
	  make_scraps( obj );
	  objcode = rOBJ_SCRAPPED;
	  break;
	case ITEM_CONTAINER:
	  if (--obj->value[3] <= 0) 
	  {
		make_scraps( obj );
		objcode = rOBJ_SCRAPPED;
	  }
	  break;
	case ITEM_ARMOR:
	  if ( ch && obj->value[0] >= 1 )
	    ch->armor += apply_ac( obj, obj->wear_loc );
	  if (--obj->value[0] <= 0)
	  {
		make_scraps( obj );
		objcode = rOBJ_SCRAPPED;
	  }
	  else
	  if ( ch && obj->value[0] >= 1 )
	    ch->armor -= apply_ac( obj, obj->wear_loc );
	  break;
	case ITEM_WEAPON:
	  if (--obj->value[0] <= 0)
	  {
		make_scraps( obj );
		objcode = rOBJ_SCRAPPED;
	  }
	  break;
    }
    return objcode;
}


/*
 * Remove an object.
 */
bool remove_obj( CHAR_DATA *ch, int iWear, bool fReplace )
{
    OBJ_DATA *obj, *tmpobj;

    if ( !ch || char_died(ch) )
	return FALSE;

    if ( ( obj = get_eq_char( ch, iWear ) ) == NULL )
	return TRUE;

    if ( !fReplace
    &&   ch->carry_number + get_obj_number( obj ) > can_carry_n( ch ) )
    {
	act( AT_PLAIN, "$d: you can't carry that many items.",
	    ch, NULL, obj->name, TO_CHAR );
	return FALSE;
    }

    if ( !fReplace )
	return FALSE;

    if ( IS_OBJ_STAT(obj, ITEM_NOREMOVE) )
    {
	act( AT_PLAIN, "You can't remove $p.", ch, obj, NULL, TO_CHAR );
	return FALSE;
    }

    if ( obj == get_eq_char( ch, WEAR_WIELD )
    && ( tmpobj = get_eq_char( ch, WEAR_DUAL_WIELD)) != NULL )
       tmpobj->wear_loc = WEAR_WIELD;

    unequip_char( ch, obj );

    act( AT_ACTION, "$n stops using $p.", ch, obj, NULL, TO_ROOM );
    act( AT_ACTION, "You stop using $p.", ch, obj, NULL, TO_CHAR );
    oprog_remove_trigger( ch, obj );
    return TRUE;
}

/*
 * See if char could be capable of dual-wielding		-Thoric
 */
bool could_dual( CHAR_DATA *ch )
{
  if ( IS_NPC(ch) )
    return TRUE;
  if ( ch->pcdata->learned[gsn_dual_wield] )
    return TRUE;

  return FALSE;
}

/*
 * See if char can dual wield at this time			-Thoric
 */
bool can_dual( CHAR_DATA *ch )
{
   if ( !could_dual(ch) )
     return FALSE;

   if ( get_eq_char( ch, WEAR_DUAL_WIELD ) )
   {
	send_to_char( "You are already wielding two weapons!\n", ch );
	return FALSE;
   }
   if ( get_eq_char( ch, WEAR_HOLD ) )
   {
	send_to_char( "You cannot dual wield while holding something!\n", ch );
	return FALSE;
   }
   return TRUE;
}


/*
 * Check to see if there is room to wear another object on this location
 * (Layered clothing support)
 */
bool can_layer( CHAR_DATA *ch, OBJ_DATA *obj, sh_int wear_loc )
{
    OBJ_DATA   *otmp;
    sh_int	bitlayers = 0;
    sh_int	objlayers = obj->pIndexData->layers;

    for ( otmp = ch->first_carrying; otmp; otmp = otmp->next_content )
		if ( otmp->wear_loc == wear_loc )
		{
			if ( !otmp->pIndexData->layers )
			return FALSE;
			else
			bitlayers |= otmp->pIndexData->layers;
		}

    if ( (bitlayers && !objlayers) || bitlayers > objlayers )
		return FALSE;
    if ( !bitlayers || ((bitlayers & ~objlayers) == bitlayers) )
		return TRUE;
    return FALSE;
}

/*
 * Wear one object.
 * Optional replacement of existing objects.
 * Big repetitive code, ick.
 * Restructured a bit to allow for specifying body location	-Thoric
 */
static void finish_wear( CHAR_DATA *ch, OBJ_DATA *obj, int iWear )
{
    equip_char( ch, obj, iWear );
    if ( !char_died(ch) && !obj_extracted(obj) && obj->carried_by == ch && obj->wear_loc != WEAR_NONE )
        oprog_wear_trigger( ch, obj );
}

void wear_obj( CHAR_DATA *ch, OBJ_DATA *obj, bool fReplace, int wear_bit )
{
//  char buf[MAX_STRING_LENGTH];
    OBJ_DATA *tmpobj;
    sh_int bit, tmp;
    bool check_size;

    if ( !ch || !obj || char_died(ch) || obj_extracted(obj) )
        return;

    separate_obj( obj );
    
    if ( wear_bit > -1 )
    {
	bit = wear_bit;
	if ( !CAN_WEAR(obj, bit) )
	{
	    if ( fReplace )
	    {
			switch( bit )
			{
				case ITEM_HOLD:
				send_to_char( "You cannot hold that.\n", ch );
				break;
				case ITEM_WIELD:
				send_to_char( "You cannot wield that.\n", ch );
				break;
				default:
					ch_printf( ch, "You cannot wear that on your %s.\n", get_flag_name(w_flags, bit, ITEM_WEAR_MAX) );
			}
	    }
	    return;
	}
    }
    else
    {
	for ( bit = -1, tmp = 1; tmp < ITEM_WEAR_MAX; tmp++ )
	{
	    if ( CAN_WEAR(obj, tmp) )
	    {
			bit = tmp;
			break;
	    }
	}
    }

    
    check_size = FALSE;
    
    if (  bit == ITEM_WIELD ||   bit == ITEM_HOLD 
    || obj->item_type == ITEM_LIGHT ||   bit == ITEM_WEAR_SHIELD )
       check_size = FALSE;
    else if ( ch->race == RACE_DEFEL )
       check_size = bit != ITEM_WEAR_WRIST;
    else if ( !IS_NPC(ch) )
      switch (ch->race)
      {
          default:
          case RACE_TRANDOSHAN:
          case RACE_VERPINE:
          case RACE_HUMAN:
          case RACE_ADARIAN:
          case RACE_RODIAN:
		  case RACE_NOGHRI:
          case RACE_TWI_LEK:
             
             if ( !IS_OBJ_STAT(obj, ITEM_HUMAN_SIZE) )
                 check_size = TRUE;
             break;
             
          case RACE_HUTT:
             
              if ( !IS_OBJ_STAT(obj, ITEM_HUTT_SIZE) )
                 check_size = TRUE;
             break;
          
          case RACE_GAMORREAN:
          case RACE_MON_CALAMARI:    
          case RACE_QUARREN:
          case RACE_WOOKIEE:
             
              if ( !IS_OBJ_STAT(obj, ITEM_LARGE_SIZE) )
                 check_size = TRUE;
             break;
          
          case RACE_CHADRA_FAN:
          case RACE_EWOK:
          case RACE_JAWA:
          case RACE_SULLUSTAN:
              if ( !IS_OBJ_STAT(obj, ITEM_SMALL_SIZE) )
                 check_size = TRUE;
             break;
             
    }
    
    /* 
       this seems redundant but it enables both multiple sized objects to be 
       used as well as objects with no size flags at all 
    */               
   
   if ( check_size )
   { 
    if ( ch->race == RACE_DEFEL && ( bit != ITEM_WEAR_WRIST ) )
    {
	act( AT_MAGIC, "It is against your nature to wear anything that might make you visible.", ch, NULL, NULL, TO_CHAR );
	act( AT_ACTION, "$n wants to use $p, but doesn't.",
	    ch, obj, NULL, TO_ROOM );
	return;
    }
     
    if ( IS_OBJ_STAT(obj, ITEM_HUTT_SIZE) )
    {
	act( AT_MAGIC, "That item is too big for you.", ch, NULL, NULL, TO_CHAR );
	act( AT_ACTION, "$n tries to use $p, but it is too big.",
	    ch, obj, NULL, TO_ROOM );
	return;
    }
    
    if ( IS_OBJ_STAT(obj, ITEM_LARGE_SIZE) || IS_OBJ_STAT(obj, ITEM_HUMAN_SIZE) )
    {
	act( AT_MAGIC, "That item is the wrong size for you.", ch, NULL, NULL, TO_CHAR );
	act( AT_ACTION, "$n tries to use $p, but can't.",
	    ch, obj, NULL, TO_ROOM );
	return;
    }

    if ( IS_OBJ_STAT(obj, ITEM_SMALL_SIZE) )
    {
	act( AT_MAGIC, "That item is too small for you.", ch, NULL, NULL, TO_CHAR );
	act( AT_ACTION, "$n tries to use $p, but it is too small.",
	    ch, obj, NULL, TO_ROOM );
	return;
    }
   }
   
    if ( bit == -1
    &&  ( obj->item_type != ITEM_LIGHT || !CAN_WEAR(obj, ITEM_TAKE) ) )
    {
	if ( fReplace )
	  send_to_char( "You can't wear, wield, or hold that.\n", ch );
	return;
    }

    /* currently cannot have a light in non-light position */
    if ( obj->item_type == ITEM_LIGHT )
    {
	if ( !remove_obj( ch, WEAR_LIGHT, fReplace ) )
	    return;  
	if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	    return;
	if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
        {
          if ( !obj->action_desc || obj->action_desc[0]=='\0' )
  	  {
  	    act( AT_ACTION, "$n holds $p as a light.", ch, obj, NULL, TO_ROOM );
	    act( AT_ACTION, "You hold $p as your light.",  ch, obj, NULL, TO_CHAR );
           }
	   else
	    actiondesc( ch, obj, NULL );
        }
        if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
            return;
        finish_wear( ch, obj, WEAR_LIGHT );
	return;
    }

    switch ( bit )
    {
	default:
        bug( "%s: unknown/unused item_wear bit %d", __func__, bit );
	    if ( fReplace )
	      send_to_char( "You can't wear, wield, or hold that.\n", ch );
	    return;

	case ITEM_WEAR_FINGER:
	    if ( get_eq_char( ch, WEAR_FINGER_L )
	    &&   get_eq_char( ch, WEAR_FINGER_R ) )
	    {
	        bool removed = remove_obj( ch, WEAR_FINGER_L, fReplace );
	        if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	          return;
	        if ( !removed )
	        {
	          if ( !remove_obj( ch, WEAR_FINGER_R, fReplace ) )
	            return;
	          if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	            return;
	        }
	    }

	    if ( !get_eq_char( ch, WEAR_FINGER_L ) )
	    {
                if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
                {
                 if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
                 {  
                  act( AT_ACTION, "$n slips $s left finger into $p.",    ch, obj, NULL, TO_ROOM );
		  act( AT_ACTION, "You slip your left finger into $p.",  ch, obj, NULL, TO_CHAR );
                 }
        	 else
	          actiondesc( ch, obj, NULL );
                }
		if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
		  return;
		finish_wear( ch, obj, WEAR_FINGER_L );
		return;
	    }

	    if ( !get_eq_char( ch, WEAR_FINGER_R ) )
	    {
                if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
                {
                 if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
                 {  
      		  act( AT_ACTION, "$n slips $s right finger into $p.",   ch, obj, NULL, TO_ROOM );
		  act( AT_ACTION, "You slip your right finger into $p.", ch, obj, NULL, TO_CHAR );
                 }
        	 else
	          actiondesc( ch, obj, NULL );
                }
		if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
		  return;
		finish_wear( ch, obj, WEAR_FINGER_R );
		return;
	    }

        bug( "%s: no free finger.", __func__ );
	    send_to_char( "You already wear something on both fingers.\n", ch );
	    return;

	case ITEM_WEAR_NECK:
	    if ( get_eq_char( ch, WEAR_NECK_1 ) != NULL
	    &&   get_eq_char( ch, WEAR_NECK_2 ) != NULL )
	    {
	        bool removed = remove_obj( ch, WEAR_NECK_1, fReplace );
	        if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	          return;
	        if ( !removed )
	        {
	          if ( !remove_obj( ch, WEAR_NECK_2, fReplace ) )
	            return;
	          if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	            return;
	        }
	    }

	    if ( !get_eq_char( ch, WEAR_NECK_1 ) )
	    {
                if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
                {
                 if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
                 {  
      		  act( AT_ACTION, "$n wears $p around $s neck.",   ch, obj, NULL, TO_ROOM );
		  act( AT_ACTION, "You wear $p around your neck.", ch, obj, NULL, TO_CHAR );
                 }
        	 else
	          actiondesc( ch, obj, NULL );
                }
		if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
		  return;
		finish_wear( ch, obj, WEAR_NECK_1 );
		return;
	    }

	    if ( !get_eq_char( ch, WEAR_NECK_2 ) )
	    {
                if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
                {
                 if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
                 {  
      		  act( AT_ACTION, "$n wears $p around $s neck.",   ch, obj, NULL, TO_ROOM );
		  act( AT_ACTION, "You wear $p around your neck.", ch, obj, NULL, TO_CHAR );
                 }
        	 else
	          actiondesc( ch, obj, NULL );
                }
		if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
		  return;
		finish_wear( ch, obj, WEAR_NECK_2 );
		return;
	    }

        bug( "%s: no free neck.", __func__ );
	    send_to_char( "You already wear two neck items.\n", ch );
	    return;

	case ITEM_WEAR_BODY:
	/*
	    if ( !remove_obj( ch, WEAR_BODY, fReplace ) )
	      return;
	*/
	    if ( !can_layer( ch, obj, WEAR_BODY ) )
	    {
		send_to_char( "It won't fit overtop of what you're already wearing.\n", ch );
		return;
	    }
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n fits $p on $s body.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You fit $p on your body.", ch, obj, NULL, TO_CHAR );
             }
             else
	      actiondesc( ch, obj, NULL );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_BODY );
	    return;

	case ITEM_WEAR_HEAD:
	    if ( ch->race == RACE_VERPINE || ch->race == RACE_TWI_LEK )
	    {
		send_to_char( "You cant wear anything on your head.\n", ch );
		return;
	    }
	    if ( !remove_obj( ch, WEAR_HEAD, fReplace ) )
	      return;
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n dons $p upon $s head.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You don $p upon your head.", ch, obj, NULL, TO_CHAR );
             }
             else
	      actiondesc( ch, obj, NULL );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_HEAD );
	    return;

	case ITEM_WEAR_EYES:
	    if ( !remove_obj( ch, WEAR_EYES, fReplace ) )
	      return;
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n places $p on $s eyes.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You place $p on your eyes.", ch, obj, NULL, TO_CHAR );
             }
             else
	      actiondesc( ch, obj, NULL );
           }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_EYES );
	    return;

	case ITEM_WEAR_EARS:
	    if ( ch->race == RACE_VERPINE )
	    {
		send_to_char( "What ears?.\n", ch );
		return;
	    }
	    if ( !remove_obj( ch, WEAR_EARS, fReplace ) )
	      return;
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n wears $p on $s ears.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You wear $p on your ears.", ch, obj, NULL, TO_CHAR );
             }
             else
             actiondesc( ch, obj, NULL );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_EARS );
	    return;

	case ITEM_WEAR_LEGS:
/*
	    if ( !remove_obj( ch, WEAR_LEGS, fReplace ) )
	      return;
*/
	    if ( ch->race == RACE_HUTT )
	    {
		send_to_char( "Hutts don't have legs.\n", ch );
		return;
	    }
	    if ( !can_layer( ch, obj, WEAR_LEGS ) )
	    {
		send_to_char( "It won't fit overtop of what you're already wearing.\n", ch );
		return;
	    }
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n slips into $p.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You slip into $p.", ch, obj, NULL, TO_CHAR );
             }
             else
             actiondesc( ch, obj, NULL );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_LEGS );
	    return;

	case ITEM_WEAR_FEET:
/*
	    if ( !remove_obj( ch, WEAR_FEET, fReplace ) )
	      return;
*/
	    if ( ch->race == RACE_HUTT )
	    {
		send_to_char( "Hutts don't have feet!\n", ch );
		return;
	    }
	    if ( !can_layer( ch, obj, WEAR_FEET ) )
	    {
		send_to_char( "It won't fit overtop of what you're already wearing.\n", ch );
		return;
	    }
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n wears $p on $s feet.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You wear $p on your feet.", ch, obj, NULL, TO_CHAR );
             }
             else
             actiondesc( ch, obj, NULL );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_FEET );
	    return;

	case ITEM_WEAR_HANDS:
/*
	    if ( !remove_obj( ch, WEAR_HANDS, fReplace ) )
	      return;
*/
	    if ( !can_layer( ch, obj, WEAR_HANDS ) )
	    {
		send_to_char( "It won't fit overtop of what you're already wearing.\n", ch );
		return;
	    }
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n wears $p on $s hands.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You wear $p on your hands.", ch, obj, NULL, TO_CHAR );
             }
             else
             actiondesc( ch, obj, NULL );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_HANDS );
	    return;

	case ITEM_WEAR_ARMS:
/*
	    if ( !remove_obj( ch, WEAR_ARMS, fReplace ) )
	      return;
*/
	    if ( !can_layer( ch, obj, WEAR_ARMS ) )
	    {
		send_to_char( "It won't fit overtop of what you're already wearing.\n", ch );
		return;
	    }
	    if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n wears $p on $s arms.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You wear $p on your arms.", ch, obj, NULL, TO_CHAR );
             }
             else
             actiondesc( ch, obj, NULL );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_ARMS );
	    return;

	case ITEM_WEAR_ABOUT:
	/*
	    if ( !remove_obj( ch, WEAR_ABOUT, fReplace ) )
	      return;
	*/
	    if ( !can_layer( ch, obj, WEAR_ABOUT ) )
	    {
		send_to_char( "It won't fit overtop of what you're already wearing.\n", ch );
		return;
	    }
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n wears $p about $s body.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You wear $p about your body.", ch, obj, NULL, TO_CHAR );
             }
             else
             actiondesc( ch, obj, NULL );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_ABOUT );
	    return;

	case ITEM_WEAR_WAIST:
/*
	    if ( !remove_obj( ch, WEAR_WAIST, fReplace ) )
	      return;
*/
	    if ( !can_layer( ch, obj, WEAR_WAIST ) )
	    {
		send_to_char( "It won't fit overtop of what you're already wearing.\n", ch );
		return;
	    }
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n wears $p about $s waist.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You wear $p about your waist.", ch, obj, NULL, TO_CHAR );
             }
             else
             actiondesc( ch, obj, NULL );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_WAIST );
	    return;

	case ITEM_WEAR_WRIST:
	    if ( get_eq_char( ch, WEAR_WRIST_L )
	    &&   get_eq_char( ch, WEAR_WRIST_R ) )
	    {
	       bool removed = remove_obj( ch, WEAR_WRIST_L, fReplace );
	       if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	         return;
	       if ( !removed )
	       {
	         if ( !remove_obj( ch, WEAR_WRIST_R, fReplace ) )
	           return;
	         if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	           return;
	       }
	    }

	    if ( !get_eq_char( ch, WEAR_WRIST_L ) )
	    {
		if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
		{
                 if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
                 {  
      		   act( AT_ACTION, "$n fits $p around $s left wrist.",
			ch, obj, NULL, TO_ROOM );
		   act( AT_ACTION, "You fit $p around your left wrist.",
			ch, obj, NULL, TO_CHAR );
                 }
                 else
                  actiondesc( ch, obj, NULL );
		}
		if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
		  return;
		finish_wear( ch, obj, WEAR_WRIST_L );
		return;
	    }

	    if ( !get_eq_char( ch, WEAR_WRIST_R ) )
	    {
              if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
              {
               if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
               {  
      		act( AT_ACTION, "$n fits $p around $s right wrist.",
			ch, obj, NULL, TO_ROOM );
		act( AT_ACTION, "You fit $p around your right wrist.",
			ch, obj, NULL, TO_CHAR );
               }
               else
                actiondesc( ch, obj, NULL );
              }
		if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
		  return;
		finish_wear( ch, obj, WEAR_WRIST_R );
		return;
	    }

        bug( "%s: no free wrist.", __func__ );
	    send_to_char( "You already wear two wrist items.\n", ch );
	    return;

	case ITEM_WEAR_SHIELD:
	    if ( !remove_obj( ch, WEAR_SHIELD, fReplace ) )
	      return;
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n uses $p as an energy shield.", ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You use $p as an energy shield.", ch, obj, NULL, TO_CHAR );
             }
             else
              actiondesc( ch, obj, NULL );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_SHIELD );
	    return;

    	case ITEM_MISSILE_WIELD:
	case ITEM_WIELD:
	{
	    const bool missile = bit == ITEM_MISSILE_WIELD;
	    const bool two_handed = IS_OBJ_STAT(obj, ITEM_TWO_HANDS);
	    OBJ_DATA *missile_weapon = get_eq_char(ch, WEAR_MISSILE_WIELD);
	    if ( (two_handed && get_eq_char(ch, WEAR_HOLD))
	         || (!missile && missile_weapon && (two_handed || IS_OBJ_STAT(missile_weapon, ITEM_TWO_HANDS))) )
	    {
	        send_to_char("Both hands are needed to wield that weapon.\n", ch);
	        return;
	    }
	    if ( missile_weapon && !missile && get_eq_char(ch, WEAR_WIELD) )
	    {
	        send_to_char("You are already wielding two weapons!\n", ch);
	        return;
	    }
	    if ( missile && get_eq_char(ch, WEAR_DUAL_WIELD) )
	    {
	        send_to_char("You are already wielding two weapons!\n", ch);
	        return;
	    }
	    if ( (tmpobj  = get_eq_char( ch, WEAR_WIELD )) != NULL &&   !could_dual(ch) )
	    {
		send_to_char( "You're already wielding something.\n", ch );
		return;
	    }

	    if ( tmpobj )
	    {
		if ( can_dual(ch) )
		{
		    if ( get_obj_weight( obj ) + get_obj_weight( tmpobj ) > str_app[get_curr_str(ch)].wield )
		    {
			send_to_char( "It is too heavy for you to wield.\n", ch );
			return;
	      	    }

		    if( BV_IS_SET( tmpobj->objflags, ITEM_TWO_HANDS ) )
		    {
			send_to_char("Both hands are occupied wielding that weapon.\n",ch);
			return;
		    }

		    if( BV_IS_SET( obj->objflags, ITEM_TWO_HANDS  ) )
		    {
			send_to_char("You need two hands to wield that weapon.\n",ch);
			return;
		    }

                    if ( missile && !remove_obj(ch, WEAR_MISSILE_WIELD, fReplace) )
                        return;
                    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
                        return;
                    if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
                    {
                     if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
                     {  
      	  	      act( AT_ACTION, "$n dual-wields $p.", ch, obj, NULL, TO_ROOM );
		      act( AT_ACTION, "You dual-wield $p.", ch, obj, NULL, TO_CHAR );
                     }
                     else
                      actiondesc( ch, obj, NULL );
                    }
		    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
		      return;
		    finish_wear( ch, obj, missile ? WEAR_MISSILE_WIELD : WEAR_DUAL_WIELD );
		}
	        return;
	    }

	    if ( get_obj_weight( obj ) > str_app[get_curr_str(ch)].wield )
	    {
		send_to_char( "It is too heavy for you to wield.\n", ch );
		return;
	    }

	    if( BV_IS_SET( obj->objflags, ITEM_TWO_HANDS ) && ch->race == RACE_HUTT )
	    {
		send_to_char("A Hutt cannot wield two handed weapons.\n",ch);
		return;
	    }

            if ( missile && !remove_obj(ch, WEAR_MISSILE_WIELD, fReplace) )
                return;
            if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
                return;
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n wields $p.", ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You wield $p.", ch, obj, NULL, TO_CHAR );
             }
             else
              actiondesc( ch, obj, NULL );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, missile ? WEAR_MISSILE_WIELD : WEAR_WIELD );
	    return;
	}

	case ITEM_HOLD:
	{
	    OBJ_DATA *weapon = get_eq_char(ch, WEAR_WIELD);
	    OBJ_DATA *missile = get_eq_char(ch, WEAR_MISSILE_WIELD);
	    if ( (weapon && IS_OBJ_STAT(weapon, ITEM_TWO_HANDS))
	         || (missile && IS_OBJ_STAT(missile, ITEM_TWO_HANDS)) )
	    {
	        send_to_char("Both hands are occupied wielding that weapon.\n", ch);
	        return;
	    }
	    if ( get_eq_char( ch, WEAR_DUAL_WIELD )
         || ( get_eq_char( ch, WEAR_WIELD )
         && ( get_eq_char( ch, WEAR_MISSILE_WIELD ) ) ) )		
	    {
		send_to_char( "You cannot hold something AND two weapons!\n", ch );
		return;
	    }
	    if ( !remove_obj( ch, WEAR_HOLD, fReplace ) )
	      return;
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
            if ( obj->item_type == ITEM_DEVICE
				|| obj->item_type == ITEM_GRENADE
				|| obj->item_type == ITEM_FOOD 
				|| obj->item_type == ITEM_PILL
				|| obj->item_type == ITEM_POTION
				|| obj->item_type == ITEM_DRINK_CON 
				|| obj->item_type == ITEM_SALVE
				|| obj->item_type == ITEM_KEY
				|| obj->item_type == ITEM_WAND
				|| obj->item_type == ITEM_STAFF
				|| obj->item_type == ITEM_SCROLL
				|| obj->item_type == ITEM_AMMO
				|| obj->item_type == ITEM_BATTERY
				|| obj->item_type == ITEM_BOLT
				|| !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
	      act( AT_ACTION, "$n holds $p in $s hands.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You hold $p in your hands.", ch, obj, NULL, TO_CHAR );
            }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_HOLD );
	    return;
	}

	case ITEM_WEAR_FLOATING:
	    if ( !can_layer( ch, obj, WEAR_FLOATING ) )
	    {
		send_to_char( "It won't fit overtop of what you're already wearing.\n", ch );
		return;
	    }
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n activates $p. $p takes up position behind $n",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You activate $p and it takes up position behind you.", ch, obj, NULL, TO_CHAR );
             }
             else
	      actiondesc( ch, obj, NULL );
           }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_FLOATING );
	    return;
	case ITEM_WEAR_OVER:
	    if ( !remove_obj( ch, WEAR_OVER, fReplace ) )
	      return;
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
            if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
            {
             if ( !obj->action_desc || obj->action_desc[0]=='\0' )  
             {  
      	      act( AT_ACTION, "$n wears $p.",   ch, obj, NULL, TO_ROOM );
	      act( AT_ACTION, "You wear $p over you.", ch, obj, NULL, TO_CHAR );
             }
             else
	      actiondesc( ch, obj, NULL );
           }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
	      return;
	    finish_wear( ch, obj, WEAR_OVER );
	    return;

	case ITEM_WEAR_DISGUISE:
	    if ( !remove_obj( ch, WEAR_DISGUISE, fReplace ) )
		return;
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
		return;
	    if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
	    {
		if ( !obj->action_desc || obj->action_desc[0] == '\0' )
		{
		    act( AT_ACTION, "$n puts on $p.", ch, obj, NULL, TO_ROOM );
		    act( AT_ACTION, "You put on $p.", ch, obj, NULL, TO_CHAR );
		}
		else
		    actiondesc( ch, obj, NULL );
	    }
	    if ( char_died(ch) || obj_extracted(obj) || obj->carried_by != ch || obj->wear_loc != WEAR_NONE )
		return;
	    finish_wear( ch, obj, WEAR_DISGUISE );
	    return;

    }
}


void do_wear( CHAR_DATA *ch, char *argument )
{
    std::string arg1;
    std::string arg2;
    OBJ_DATA *obj;
    int wear_bit;
	std::string argstr;

    if ( !ch || !ch->in_room )
	return;

    argstr = one_argument( argument ? argument : "", arg1 );
    argstr = one_argument( argstr, arg2 );
    if ( (!str_cmp(arg2, "on")  || !str_cmp(arg2, "upon") || !str_cmp(arg2, "around"))
    &&   !argstr.empty() )
	argstr = one_argument( argstr, arg2 );

    if ( arg1.empty() )
    {
	send_to_char( "Wear, wield, or hold what?\n", ch );
	return;
    }

    wear_bit = arg2.empty() ? -1 : get_wflag(arg2);
    if ( !arg2.empty() && wear_bit < 0 )
    {
        send_to_char("That is not a valid wear location.\n", ch);
        return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( !str_cmp( arg1, "all" ) )
    {
	OBJ_DATA *obj_next;

	for ( obj = ch->first_carrying; obj; obj = obj_next )
	{
	    obj_next = obj->next_content;
	    if ( obj->wear_loc == WEAR_NONE && can_see_obj( ch, obj ) )
	    {
		wear_obj( ch, obj, FALSE, -1 );
		if ( char_died(ch) )
		    return;
		if ( obj_next && (obj_extracted(obj_next) || obj_next->carried_by != ch) )
		    break;
	    }
	}
	return;
    }
    else
    {
	if ( ( obj = get_obj_carry( ch, arg1 ) ) == NULL )
	{
	    send_to_char( "You do not have that item.\n", ch );
	    return;
	}
	wear_obj( ch, obj, TRUE, wear_bit );
    }

    return;
}



void do_remove( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    OBJ_DATA *obj, *obj_next;

    if ( !ch || !ch->in_room )
	return;

    one_argument( argument ? argument : "", arg );

    if ( arg.empty() )
    {
	send_to_char( "Remove what?\n", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

   if ( !str_cmp( arg, "all" ) )  /* SB Remove all */
    {
      for ( obj = ch->first_carrying; obj != NULL ; obj = obj_next )
      {
        obj_next = obj->next_content;
        if ( obj->wear_loc != WEAR_NONE && can_see_obj ( ch, obj ) )
        {
          remove_obj ( ch, obj->wear_loc, TRUE );
          if ( char_died(ch) )
            return;
          if ( obj_next && (obj_extracted(obj_next) || obj_next->carried_by != ch) )
            break;
        }
      }
      return;
    }

    if ( ( obj = get_obj_wear( ch, arg ) ) == NULL )
    {
	send_to_char( "You are not using that item.\n", ch );
	return;
    }
    if ( (obj_next=get_eq_char(ch, obj->wear_loc)) != obj )
    {
	act( AT_PLAIN, "You must remove $p first.", ch, obj_next, NULL, TO_CHAR );
	return;
    }

    remove_obj( ch, obj->wear_loc, TRUE );
    return;
}


void do_bury( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    OBJ_DATA *obj;
    bool shovel;
    sh_int move;

    one_argument( argument, arg );

    if ( arg.empty() )
    {    
        send_to_char( "What do you wish to bury?\n", ch );
        return;
    }
    
    if ( ms_find_obj(ch) )
        return;
 
    shovel = FALSE;
    for ( obj = ch->first_carrying; obj; obj = obj->next_content )
      if ( obj->item_type == ITEM_SHOVEL )
      {
	  shovel = TRUE;
	  break;
      }

    obj = get_obj_list_rev( ch, arg, ch->in_room->last_content );
    if ( !obj )
    {
        send_to_char( "You can't find it.\n", ch );
        return;
    }

    separate_obj(obj);
    if ( !CAN_WEAR(obj, ITEM_TAKE) )
    {
		act( AT_PLAIN, "You cannot bury $p.", ch, obj, 0, TO_CHAR );
        	return;
    }
  
    switch( ch->in_room->sector_type )
    {
	case SECT_CITY:
	case SECT_WORLDCITY:
	case SECT_INDUSTRIAL:
	case SECT_INSIDE:
	    send_to_char( "The floor is too hard to dig through.\n", ch );
	    return;
	case SECT_WATER_SWIM:
	case SECT_WATER_NOSWIM:
	case SECT_OCEAN:
	case SECT_UNDERWATER:
	case SECT_LAVA:
	    send_to_char( "You cannot bury something here.\n", ch );
	    return;
	case SECT_AIR:
	    send_to_char( "What?  In the air?!\n", ch );
	    return;
	case SECT_WASTELAND:
	case SECT_FROZEN:
	case SECT_SWAMP:
	case SECT_JUNGLE:
	default:
	    break;
    }

    if ( obj->weight > (UMAX(5, (can_carry_w(ch) / 10)))
    &&  !shovel )
    {
	send_to_char( "You'd need a shovel to bury something that big.\n", ch );
	return;
    }
    
    move = (obj->weight * 50 * (shovel ? 1 : 5)) / UMAX(1, can_carry_w(ch));
    move = URANGE( 2, move, 1000 );
    if ( move > ch->move )
    {
	send_to_char( "You don't have the energy to bury something of that size.\n", ch );
	return;
    }
    ch->move -= move;
    gmcp_evt_char_vitals(ch);
    act( AT_ACTION, "You solemnly bury $p...", ch, obj, NULL, TO_CHAR );
    act( AT_ACTION, "$n solemnly buries $p...", ch, obj, NULL, TO_ROOM );
    BV_SET_BIT( obj->objflags, ITEM_BURRIED );
    WAIT_STATE( ch, URANGE( 10, move / 2, 100 ) );
    return;
}

void do_sacrifice( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    OBJ_DATA *obj;

    one_argument( argument, arg );

    if ( arg.empty() || !str_cmp( arg, ch->name ) )
    {
	send_to_char( "Junk what?", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    obj = get_obj_list_rev( ch, arg, ch->in_room->last_content );
    if ( !obj )
    {
	send_to_char( "You can't find it.\n", ch );
	return;
    }

    separate_obj(obj);
    if ( !CAN_WEAR(obj, ITEM_TAKE) )
    {
	act( AT_PLAIN, "$p is not an acceptable item.", ch, obj, 0, TO_CHAR );
	return;
    }

    if ( obj->item_type != ITEM_CONTAINER && obj->item_type != ITEM_ARMOR && obj->item_type != ITEM_TRASH
         && obj->item_type != ITEM_KEY && obj->item_type != ITEM_DRINK_CON 
         && obj->item_type != ITEM_MEDPAC )
    {
	act( AT_PLAIN, "$p is not an acceptable item.", ch, obj, 0, TO_CHAR );
	return;
    }


    oprog_sac_trigger( ch, obj );
    if ( obj_extracted(obj) )
      return;
    if ( cur_obj == obj->serial )
      global_objcode = rOBJ_SACCED;
    extract_obj( obj );
    return;
}

void do_brandish( CHAR_DATA *ch, char *argument )
{
    (void)argument;
    CHAR_DATA *vch;
    CHAR_DATA *vch_next;
    OBJ_DATA *staff;
    ch_ret retcode;
    int sn;

    if ( ( staff = get_eq_char( ch, WEAR_HOLD ) ) == NULL )
    {
	send_to_char( "You hold nothing in your hand.\n", ch );
	return;
    }

    if ( staff->item_type != ITEM_STAFF )
    {
	send_to_char( "You can brandish only with a staff.\n", ch );
	return;
    }

    GameContext *ctx = resolve_game_context(ch->game);
    sn = staff->value[3];
    if ( !IS_VALID_SN(sn)
    ||   ctx->skill_table[sn]->spell_fun == NULL )
    {
      	bug( "%s: bad sn %d.", __func__, sn );
		return;
    }

    WAIT_STATE( ch, 2 * PULSE_VIOLENCE );

    if ( staff->value[2] > 0 )
    {
      const bool handled = oprog_use_trigger(ch, staff, NULL, NULL, NULL);
      if ( char_died(ch) || !ch->in_room || obj_extracted(staff) )
          return;
      if ( !handled )
      {
        act( AT_MAGIC, "$n brandishes $p.", ch, staff, NULL, TO_ROOM );
        act( AT_MAGIC, "You brandish $p.",  ch, staff, NULL, TO_CHAR );
      }
	for ( vch = ch->in_room->first_person; vch; vch = vch_next )
	{
	    vch_next	= vch->next_in_room;
            if ( !IS_NPC( vch ) && BV_IS_SET( vch->act, PLR_WIZINVIS ) 
                  && vch->pcdata->wizinvis >= LEVEL_IMMORTAL )
                continue;
            else
	    switch ( ctx->skill_table[sn]->target )
	    {
	    default:
            bug( "%s: bad target for sn %d.", __func__, sn );
			return;

	    case TAR_IGNORE:
		if ( vch != ch )
		    continue;
		break;

	    case TAR_CHAR_OFFENSIVE:
	    case TAR_CHAR_SEMIOFFENSIVE:
		if ( IS_NPC(ch) ? IS_NPC(vch) : !IS_NPC(vch) )
		    continue;
		break;
		
	    case TAR_CHAR_DEFENSIVE:
		if ( IS_NPC(ch) ? !IS_NPC(vch) : IS_NPC(vch) )
		    continue;
		break;

	    case TAR_CHAR_SELF:
		if ( vch != ch )
		    continue;
		break;
	    }

	    retcode = obj_cast_spell( staff->value[3], staff->value[0], ch, vch, NULL );
	    if ( retcode == rCHAR_DIED || retcode == rBOTH_DIED || char_died(ch)
	         || !ch->in_room || obj_extracted(staff) )
	        return;
	}
    }

    if ( --staff->value[2] <= 0 )
    {
	act( AT_MAGIC, "$p blazes bright and vanishes from $n's hands!", ch, staff, NULL, TO_ROOM );
	act( AT_MAGIC, "$p blazes bright and is gone!", ch, staff, NULL, TO_CHAR );
	if ( staff->serial == cur_obj )
	  global_objcode = rOBJ_USED;
	extract_obj( staff );
    }

    return;
}



void do_zap( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    CHAR_DATA *victim;
    OBJ_DATA *wand;
    OBJ_DATA *obj;
    ch_ret retcode;

    one_argument( argument, arg );
    if ( arg.empty() && !ch->fighting )
    {
	send_to_char( "Zap whom or what?\n", ch );
	return;
    }

    if ( ( wand = get_eq_char( ch, WEAR_HOLD ) ) == NULL )
    {
	send_to_char( "You hold nothing in your hand.\n", ch );
	return;
    }

    if ( wand->item_type != ITEM_WAND )
    {
	send_to_char( "You can zap only with a wand.\n", ch );
	return;
    }

    obj = NULL;
    if ( arg.empty() )
    {
	if ( ch->fighting )
	{
	    victim = who_fighting( ch );
	}
	else
	{
	    send_to_char( "Zap whom or what?\n", ch );
	    return;
	}
    }
    else
    {
	if ( ( victim = get_char_room ( ch, arg ) ) == NULL
	&&   ( obj    = get_obj_here  ( ch, arg ) ) == NULL )
	{
	    send_to_char( "You can't find it.\n", ch );
	    return;
	}
    }

    WAIT_STATE( ch, 1 * PULSE_VIOLENCE );

    if ( wand->value[2] > 0 )
    {
	if ( victim )
	{
          const bool handled = oprog_use_trigger(ch, wand, victim, NULL, NULL);
          if ( char_died(ch) || obj_extracted(wand) || char_died(victim) )
              return;
          if ( !handled )
          {
	    act( AT_MAGIC, "$n aims $p at $N.", ch, wand, victim, TO_ROOM );
	    act( AT_MAGIC, "You aim $p at $N.", ch, wand, victim, TO_CHAR );
          }
	}
	else
	{
          const bool handled = oprog_use_trigger(ch, wand, NULL, obj, NULL);
          if ( char_died(ch) || obj_extracted(wand) || obj_extracted(obj) )
              return;
          if ( !handled )
          {
	    act( AT_MAGIC, "$n aims $p at $P.", ch, wand, obj, TO_ROOM );
	    act( AT_MAGIC, "You aim $p at $P.", ch, wand, obj, TO_CHAR );
          }
	}

	retcode = obj_cast_spell( wand->value[3], wand->value[0], ch, victim, obj );
	if ( retcode == rCHAR_DIED || retcode == rBOTH_DIED || char_died(ch) || obj_extracted(wand) )
	    return;
    }

    if ( --wand->value[2] <= 0 )
    {
      act( AT_MAGIC, "$p explodes into fragments.", ch, wand, NULL, TO_ROOM );
      act( AT_MAGIC, "$p explodes into fragments.", ch, wand, NULL, TO_CHAR );
      if ( wand->serial == cur_obj )
        global_objcode = rOBJ_USED;
      extract_obj( wand );
    }

    return;
}

/*
 * Save items in a clan storage room			-Scryn & Thoric
 */
void save_clan_storeroom( CHAR_DATA *ch, CLAN_DATA *clan )
{
    FILE *fp;
    char filename[256];
    sh_int templvl;
    OBJ_DATA *contents;

    if ( !clan )
    {
      	bug( "%s: Null clan pointer!", __func__ );
		return;
    }

    if ( !ch )
    {
      	bug( "%s: Null ch pointer!", __func__ );
		return;
    }

    SPRINTF( filename, "%s%s.vault", CLAN_DIR, clan->filename );
    if ( ( fp = fopen( filename, "w" ) ) == NULL )
    {
      	bug( "%s: fopen", __func__ );
		perror( filename );
    }
    else
    {
	templvl = ch->top_level;
	ch->top_level = LEVEL_HERO;		/* make sure EQ doesn't get lost */
        contents = ch->in_room->last_content;
        if (contents)
	  fwrite_obj(ch, contents, fp, 0, OS_CARRY );
	fprintf( fp, "#END\n" );
	ch->top_level = templvl;
	FCLOSE( fp );
	return;
    }
    return;
}

static void auction_cleanup_char_impl( CHAR_DATA *ch, bool return_to_seller )
{
    GameContext *ctx = resolve_game_context(ch ? ch->game : nullptr);
    AUCTION_DATA *auc = ctx ? ctx->auction : nullptr;
    if ( !ch || !auc )
        return;

    if ( auc->item != NULL )
    {
        if ( ch == auc->seller )
        {
            OBJ_DATA *item = auc->item;
            CHAR_DATA *buyer = auc->buyer;
            int bet = auc->bet;

            auc->item = NULL;
            auc->seller = NULL;
            auc->buyer = NULL;
            auc->bet = 0;
            auc->going = 0;
            auc->pulse = 0;
            auc->starting = 0;

            if ( buyer && buyer != ch && !char_died( buyer ) )
            {
                buyer->gold += bet;
                send_to_char( "Your money has been returned.\n", buyer );
            }

            talk_auction( str_printf( "Sale of %s has been cancelled.",
                item->short_descr ? item->short_descr : "an item" ) );

            if ( !obj_extracted( item ) )
            {
                if ( return_to_seller )
                {
                    if ( !ch->in_room || ( ch->carry_number + get_obj_number( item ) <= can_carry_n( ch )
                                          && ch->carry_weight + get_obj_weight( item ) <= can_carry_w( ch ) ) )
                    {
                        obj_to_char( item, ch );
                    }
                    else
                    {
                        act( AT_PLAIN, "You drop $p as it is just too much to carry with everything else you're carrying.",
                             ch, item, NULL, TO_CHAR );
                        obj_to_room( item, ch->in_room );
                    }
                    send_to_char( "Your item has been returned.\n", ch );
                }
                else
                {
                    extract_obj( item );
                }
            }
            return;
        }
        else if ( ch == auc->buyer )
        {
            OBJ_DATA *item = auc->item;
            CHAR_DATA *seller = auc->seller;
            int bet = auc->bet;

            auc->item = NULL;
            auc->seller = NULL;
            auc->buyer = NULL;
            auc->bet = 0;
            auc->going = 0;
            auc->pulse = 0;
            auc->starting = 0;

            if ( bet > 0 )
                ch->gold += bet;

            talk_auction( str_printf( "Auction of %s has been cancelled.",
                item->short_descr ? item->short_descr : "an item" ) );

            if ( seller && !char_died( seller ) )
            {
                if ( ( seller->carry_weight + get_obj_weight( item ) ) > can_carry_w( seller )
                  && seller->in_room )
                {
                    act( AT_PLAIN, "You drop $p as it is just too much to carry with everything else you're carrying.",
                         seller, item, NULL, TO_CHAR );
                    obj_to_room( item, seller->in_room );
                }
                else
                {
                    obj_to_char( item, seller );
                }
                send_to_char( "Your item has been returned.\n", seller );
                if ( seller->game && BV_IS_SET( seller->game->get_sysdata()->save_flags, SV_AUCTION ) )
                    save_char_obj( seller );
            }
            else if ( !obj_extracted( item ) )
            {
                extract_obj( item );
            }
            return;
        }
    }

    if ( auc->seller == ch )
        auc->seller = NULL;
    if ( auc->buyer == ch )
        auc->buyer = NULL;
}

void auction_cleanup_char( CHAR_DATA *ch )
{
    auction_cleanup_char_impl( ch, FALSE );
}

void auction_cleanup_char_for_quit( CHAR_DATA *ch )
{
    auction_cleanup_char_impl( ch, TRUE );
}

/* put an item on auction, or see the stats on the current item or bet */
void do_auction (CHAR_DATA *ch, char *argument)
{
    OBJ_DATA *obj;
    std::string arg1;
    std::string arg2;
	std::string argstr;
    std::string buf;

    argstr = one_argument (argument, arg1);

    if (IS_NPC(ch)) /* NPC can be extracted at any time and thus can't auction! */
	return;
    
    if ( !ch->in_room || (!BV_IS_SET( ch->in_room->room_flags , ROOM_HOTEL ) && !BV_IS_SET( ch->in_room->room_flags , ROOM_SAFE )) )
    {
       set_char_color ( AT_LBLUE, ch );
       send_to_char ( "\nYou must go to an auction hall to do that!\n", ch );
       return;
    }

    AUCTION_DATA *auc = resolve_game_context(ch->game)->auction;
    if ( !auc )
        return;
    
    if ( ( time_info.hour > 18 || time_info.hour < 9 ) && auc->item == NULL )
    {
        set_char_color ( AT_LBLUE, ch );
        send_to_char ( "\nThe auctioneer has retired for the evening...\n", ch );
        return;
    }

    if (arg1.empty())
    {
        if (auc->item != NULL)
        {
	    AFFECT_DATA *paf;	    
  	    obj = auc->item;

            /* show item data here */
            if (auc->bet > 0)
                buf = str_printf("Current bid on this item is %d credits.\n",auc->bet);
            else
                buf = "No bids on this item have been received.\n";
	       set_char_color ( AT_BLUE, ch );
            send_to_char (buf,ch);
/*          spell_identify (0, LEVEL_HERO - 1, ch, auc->item); */

	    buf = str_printf(
		"Object '%s' is %s, special properties: %s.\nIts weight is %d, value is %d.\n",
		obj->name,
		aoran( item_type_name( obj ) ).c_str(),
		extra_bit_name( obj->objflags ).c_str(),
		obj->weight,
		obj->cost );
	    set_char_color( AT_LBLUE, ch );
	    send_to_char( buf, ch );
           
            buf = str_printf( "Worn on: %s\n", 
                     bitset_to_string(obj->wear_flags , w_flags ).c_str());
            send_to_char( buf, ch );

	    set_char_color( AT_BLUE, ch );

	    switch ( obj->item_type )
	    {
		case ITEM_ARMOR:
		  ch_printf( ch, "Current armor class is %d. ( based on current condition )\n", obj->value[0] );
		  ch_printf( ch, "Maximum armor class is %d. ( based on top condition )\n", obj->value[1] );
		  break;

		case ITEM_WEAPON:
		{
		  const char *weapon_type = "None";
		  for ( int w = WEAPON_FIRST + 1; w < WEAPON_MAX; w++ )
		  {
		      if ( BV_IS_SET( obj->objflags, w ) )
		      {
			  const char *wname = flag_bit_name( w, obj_flag_table );
			  if ( wname && *wname )
			      weapon_type = wname;
			  break;
		      }
		  }
		  ch_printf( ch, "Weapon type: %s.  Damage is %d to %d (average %d).\n",
		      weapon_type, obj->value[1], obj->value[2],
		      ( obj->value[1] + obj->value[2] ) / 2 );
		  if ( BV_IS_SET( obj->objflags, WEAPON_BLASTER )
		       || BV_IS_SET( obj->objflags, WEAPON_LIGHTSABER )
		       || BV_IS_SET( obj->objflags, WEAPON_VIBRO_BLADE )
		       || BV_IS_SET( obj->objflags, WEAPON_FORCE_PIKE )
		       || BV_IS_SET( obj->objflags, WEAPON_VIBRO_AXE )
		       || BV_IS_SET( obj->objflags, WEAPON_BOWCASTER ) )
		  {
		      ch_printf( ch, "It has %d out of %d charges remaining.\n",
			  obj->value[4], obj->value[5] );
		  }
		  break;
		}

		case ITEM_DEVICE:
		{
		  SKILLTYPE *sktmp = ( obj->value[3] >= 0 ) ? get_skilltype( obj->value[3] ) : NULL;
		  ch_printf( ch, "Has %d(%d) charges of level %d%s%s%s.\n",
		      obj->value[1], obj->value[2], obj->value[0],
		      sktmp ? " '" : "",
		      sktmp ? sktmp->name : "",
		      sktmp ? "'" : "" );
		  break;
		}

		case ITEM_CONTAINER:
		  ch_printf( ch, "Capacity: %d.\n", obj->value[0] );
		  break;

		case ITEM_FIGHTERCOMP:
		case ITEM_MIDCOMP:
		case ITEM_CAPITALCOMP:
		{
		  const char *ship_class = ( obj->item_type == ITEM_FIGHTERCOMP ) ? "Fighter"
		      : ( obj->item_type == ITEM_MIDCOMP ) ? "Midsize" : "Capital";
		  ch_printf( ch, "Ship class: %s.  Module: %s, Mod: %d, Size: %d, Cond: %d%%.\n",
		      ship_class, show_mod_type2( obj->value[1] ),
		      obj->value[3], obj->value[2], obj->value[0] );
		  break;
		}

		case ITEM_AMMO:
		case ITEM_MEDPAC:
		  ch_printf( ch, "It has %d charges.\n", obj->value[0] );
		  break;

		case ITEM_BATTERY:
		  ch_printf( ch, "It has %d units of charge.\n", obj->value[0] );
		  break;
	    }
         
	    for ( paf = obj->pIndexData->first_affect; paf; paf = paf->next )
		showaffect( ch, paf );
        
	    for ( paf = obj->first_affect; paf; paf = paf->next )
		showaffect( ch, paf );
	    if ( ( obj->item_type == ITEM_CONTAINER ) && ( obj->first_content ) )
	    {
		set_char_color( AT_OBJECT, ch );
		send_to_char( "Contents:\n", ch );
		show_list_to_char( obj->first_content, ch, TRUE, FALSE );
	    }

	    if (IS_IMMORTAL(ch))
	    {
		buf = str_printf("Seller: %s.  Bidder: %s.  Round: %d.\n",
                        auc->seller ? auc->seller->name : "(none)",
                        auc->buyer ? auc->buyer->name : "(none)",
                        (auc->going + 1));
		send_to_char(buf, ch);
		buf = str_printf("Time left in round: %d.\n", auc->pulse);
		send_to_char(buf, ch);
	    }
            return;
	}
	else
	{
	    set_char_color ( AT_LBLUE, ch );
	    send_to_char ( "\nThere is nothing being auctioned right now.  What would you like to auction?\n", ch );
	    return;
	}
    }

    if ( IS_IMMORTAL(ch) && !str_cmp(arg1,"stop"))
    {
      if (auc->item == NULL)
      {
        send_to_char ("There is no auction to stop.\n",ch);
        return;
      }
      else /* stop the auction */
      {
        OBJ_DATA *item = auc->item;
        CHAR_DATA *seller = auc->seller;
        CHAR_DATA *buyer = auc->buyer;
        int bet = auc->bet;

        auc->item = NULL;
        auc->seller = NULL;
        auc->buyer = NULL;
        auc->bet = 0;
        auc->going = 0;
        auc->pulse = 0;
        auc->starting = 0;

	set_char_color ( AT_LBLUE, ch );
        buf = str_printf("Sale of %s has been stopped by an Immortal.",
                        item->short_descr);
        talk_auction (buf);
        if ( seller && !char_died(seller) )
        {
            obj_to_char (item, seller);
	    if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_AUCTION ) )
	        save_char_obj(seller);
        }
        else if ( !obj_extracted(item) )
        {
            extract_obj(item);
        }
        if (buyer != NULL && buyer != seller && !char_died(buyer)) /* return money to the buyer */
        {
            buyer->gold += bet;
            send_to_char ("Your money has been returned.\n",buyer);
        }
        return;
      }
    }

    if (!str_cmp(arg1,"bid") )
    {
        if (auc->item != NULL)
        {
            int newbet;

	    if ( ch == auc->seller)
	    {
		send_to_char("You can't bid on your own item!\n", ch);
		return;
	    }

            /* make - perhaps - a bet now */
            argstr = one_argument(argstr, arg2);
            if (arg2.empty())
            {
                send_to_char ("Bid how much?\n",ch);
                return;
            }

            newbet = parsebet (auc->bet, arg2);
            if (newbet <= 0)
            {
                send_to_char ("Invalid bid amount.\n", ch);
                return;
            }
/*	    ch_printf( ch, "Bid: %d\n",newbet);	*/

	    if (newbet < auc->starting)
	    {
		send_to_char("You must place a bid that is higher than the starting bet.\n", ch);
		return;
	    }

	    /* to avoid slow auction, use a bigger amount than 100 if the bet
 	       is higher up - changed to 100 for our high economy
            */

            if ((long long)newbet < (long long)auc->bet + 100LL)
            {
                send_to_char ("You must at least bid 100 credits over the current bid.\n",ch);
                return;
            }

            if (newbet > ch->gold)
            {
                send_to_char ("You don't have that much money!\n",ch);
                return;
            }

	    if (newbet > 2000000000)
	    {
		send_to_char("You can't bid over 2 billion credits.\n", ch);
		return;
	    }

            /* the actual bet is OK! */

            /* return the gold to the last buyer, if one exists */
            if (auc->buyer != NULL && auc->buyer != auc->seller)
                auc->buyer->gold += auc->bet;

            ch->gold -= newbet; /* substract the gold - important :) */
	    if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_AUCTION ) )
		save_char_obj(ch);
            auc->buyer = ch;
            auc->bet   = newbet;
            auc->going = 0;
            auc->pulse = PULSE_AUCTION; /* start the auction over again */

            buf = str_printf("A bid of %d credits has been received on %s.\n",newbet,auc->item->short_descr);
            talk_auction (buf);
            return;


        }
        else
        {
            send_to_char ("There isn't anything being auctioned right now.\n",ch);
            return;
        }
    }

/* finally... */
    if ( ms_find_obj(ch) )
	return;

    obj = get_obj_carry (ch, arg1); /* does char have the item ? */

    if (obj == NULL)
    {
        send_to_char ("You aren't carrying that.\n",ch);
        return;
    }

    if (obj->timer > 0)
    {
	send_to_char ("You can't auction objects that are decaying.\n", ch);
	return;
    }

    if ( !can_drop_obj( ch, obj ) || IS_OBJ_STAT( obj, ITEM_NODROP ) )
    {
	send_to_char ("You can't auction that item.\n", ch);
	return;
    }

    if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
    {
	send_to_char ("You can't auction prototype objects.\n", ch);
	return;
    }

    if ( auc->item != NULL )
    {
        act (AT_TELL, "Try again later - $p is being auctioned right now!",ch,auc->item,NULL,TO_CHAR);
	WAIT_STATE( ch, (int) ( 1.5 * PULSE_VIOLENCE ) );
        return;
    }

    argstr = one_argument (argstr, arg2);
    int starting_bid = 0;

    if ( !arg2.empty() )
    {
	if ( !is_number(arg2) )
	{
	    send_to_char("You must input a number at which to start the auction.\n", ch);
	    return;
	}
	errno = 0;
	char *endptr = NULL;
	long long parsed = strtoll( arg2.c_str(), &endptr, 10 );
	if ( endptr == arg2.c_str() || *endptr != '\0' || parsed < 0 )
	{
	    send_to_char("You can't auction something for less than 0 credits!\n", ch);
	    return;
	}
	if ( errno == ERANGE || parsed > 2000000000LL )
	{
	    send_to_char("You can't start an auction over 2 billion credits.\n", ch);
	    return;
	}
	starting_bid = (int)parsed;
    }

    switch (obj->item_type)
    {

    default:
        act (AT_TELL, "You cannot auction $Ts.",ch, NULL, item_type_name (obj), TO_CHAR);
        return;

/* insert any more item types here... items with a timer MAY NOT BE 
   AUCTIONED! 
*/
    case ITEM_LIGHT:
    case ITEM_TREASURE:    
    case ITEM_RARE_METAL:
    case ITEM_CRYSTAL:
    case ITEM_BOOK:
    case ITEM_FABRIC:
    case ITEM_ARMOR:
    case ITEM_CONTAINER:
    case ITEM_WEAPON:
    case ITEM_DEVICE:
    case ITEM_TOOLKIT:
    case ITEM_MEDPAC:
    case ITEM_COMLINK:
    case ITEM_AMMO:
    case ITEM_BATTERY:
    case ITEM_SCOPE:
    case ITEM_DISGUISE:
    case ITEM_FIGHTERCOMP:
    case ITEM_MIDCOMP:
    case ITEM_CAPITALCOMP:
    case ITEM_FURNITURE:
    case ITEM_SPICE:
    case ITEM_SALVE:
    case ITEM_DRINK_CON:
    case ITEM_FOOD:
	separate_obj(obj);
	obj_from_char (obj);
	if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_AUCTION ) )
	    save_char_obj(ch);
	auc->item = obj;
	auc->bet = 0;
	auc->buyer = ch;
	auc->seller = ch;
	auc->pulse = PULSE_AUCTION;
	auc->going = 0;
	auc->starting = starting_bid;

	if (auc->starting > 0)
	  auc->bet = auc->starting;

	buf = str_printf("A new item is being auctioned: %s at %d credits.", obj->short_descr, auc->starting);
	talk_auction (buf);

	return;

    } /* switch */
}



/* Make objects in rooms that are nofloor fall - Scryn 1/23/96 */

void obj_fall( OBJ_DATA *obj, bool through )
{
    EXIT_DATA *pexit;
    ROOM_INDEX_DATA *to_room;
    static int fall_count;
//  char buf[MAX_STRING_LENGTH];
    static bool is_falling; /* Stop loops from the call to obj_to_room()  -- Altrag */
	
    if ( !obj || obj_extracted(obj) || !obj->in_room || is_falling )
    	return;

    if (fall_count > 30)
    {
      	bug( "%s: object falling in loop more than 30 times", __func__ );
		extract_obj(obj);
    	fall_count = 0;
		return;
     }

     if ( BV_IS_SET( obj->in_room->room_flags, ROOM_NOFLOOR )
     &&   CAN_GO( obj, DIR_DOWN )
     &&   !IS_OBJ_STAT( obj, ITEM_MAGIC ) )
     {

	pexit = get_exit( obj->in_room, DIR_DOWN );
	if ( !pexit || !pexit->to_room )
	    return;
    	to_room = pexit->to_room;

    	if (through)
	  fall_count++;
	else
	  fall_count = 0;

	if (obj->in_room == to_room)
	{
        bug( "%s: Object falling into same room, room %d", __func__, to_room->vnum );
	    extract_obj( obj );
        return;
	}

	if (obj->in_room->first_person)
	{
	  	act( AT_PLAIN, "$p falls far below...",
			obj->in_room->first_person, obj, NULL, TO_ROOM );
		act( AT_PLAIN, "$p falls far below...",
			obj->in_room->first_person, obj, NULL, TO_CHAR );
	}
	obj_from_room( obj );
	is_falling = TRUE;
	obj = obj_to_room( obj, to_room );
	is_falling = FALSE;

	if (obj->in_room->first_person)
	{
	  	act( AT_PLAIN, "$p falls from above...", 
			obj->in_room->first_person, obj, NULL, TO_ROOM );
		act( AT_PLAIN, "$p falls from above...",
			obj->in_room->first_person, obj, NULL, TO_CHAR );
	}

 	if (!BV_IS_SET( obj->in_room->room_flags, ROOM_NOFLOOR ) && through )
	{
/*		int dam = (int)9.81*sqrt(fall_count*2/9.81)*obj->weight/2;
*/		int dam = fall_count*obj->weight/2;
		/* Damage players */
		if ( obj->in_room->first_person && number_percent() > 15 )
		{
			CHAR_DATA *rch;
			CHAR_DATA *vch = NULL;
			int chcnt = 0;
			
			for ( rch = obj->in_room->first_person; rch;
				rch = rch->next_in_room, chcnt++ )
				if ( number_range( 0, chcnt ) == 0 )
					vch = rch;
            if( vch )
            {
               act( AT_WHITE, "$p falls on $n!", vch, obj, NULL, TO_ROOM );
               act( AT_WHITE, "$p falls on you!", vch, obj, NULL, TO_CHAR );
               damage( vch, vch, dam * vch->top_level, TYPE_UNDEFINED );
               if ( obj_extracted(obj) || !obj->in_room )
               {
                   fall_count = 0;
                   return;
               }
            }
		}
    	/* Damage objects */
	    switch( obj->item_type )
     	    {
	     	case ITEM_WEAPON:
		case ITEM_ARMOR:
		    if ( (obj->value[0] - dam) <= 0 )
 		    {
   			if (obj->in_room->first_person)
			{
			act( AT_PLAIN, "$p is destroyed by the fall!", 
				obj->in_room->first_person, obj, NULL, TO_ROOM );
			act( AT_PLAIN, "$p is destroyed by the fall!",
				obj->in_room->first_person, obj, NULL, TO_CHAR );
			}
			make_scraps(obj);
			fall_count = 0;
			return;
	 	    }
		    else
	           	obj->value[0] -= dam;
		    break;
		default:
		    if ( (dam*15) > get_obj_resistance(obj) )
		    {
	              if (obj->in_room->first_person)
		      {
 			    act( AT_PLAIN, "$p is destroyed by the fall!",
			    	obj->in_room->first_person, obj, NULL, TO_ROOM );
			    act( AT_PLAIN, "$p is destroyed by the fall!",
		    		obj->in_room->first_person, obj, NULL, TO_CHAR );
		      }
		      make_scraps(obj);
		      fall_count = 0;
		      return;
		    }
		    break;
	    }
     	}
     	obj_fall( obj, TRUE );
    }
    return;
}

