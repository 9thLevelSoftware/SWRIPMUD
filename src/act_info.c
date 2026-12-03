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
*			     Informational module			   *
****************************************************************************/

#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "mud.h"

ROOM_INDEX_DATA *generate_exit( ROOM_INDEX_DATA *in_room, EXIT_DATA **pexit );

const flag_name  where_name [] =
{
	{ WEAR_LIGHT,           "<used as light>     "},
	{ WEAR_FINGER_L,        "<worn on finger>    ",},
	{ WEAR_FINGER_R,        "<worn on finger>    "},
	{ WEAR_NECK_1,          "<worn around neck>  "},
  	{ WEAR_NECK_2,          "<worn around neck>  "},
	{ WEAR_BODY,            "<worn on body>      "},
	{ WEAR_HEAD,            "<worn on head>      "},
	{ WEAR_LEGS,            "<worn on legs>      "},
	{ WEAR_FEET,            "<worn on feet>      "},
	{ WEAR_HANDS,           "<worn on hands>     "},
  	{ WEAR_ARMS,            "<worn on arms>      "},
	{ WEAR_SHIELD,          "<energy shield>     "},
	{ WEAR_ABOUT,           "<worn about body>   "},
	{ WEAR_WAIST,           "<worn about waist>  "},
	{ WEAR_WRIST_L,         "<worn around wrist> "},
	{ WEAR_WRIST_R,         "<worn around wrist> "},
  	{ WEAR_WIELD,           "<wielded>           "},
	{ WEAR_HOLD,            "<held>              "},
	{ WEAR_DUAL_WIELD,      "<dual wielded>      "},
	{ WEAR_EARS,            "<worn on ears>      "},
	{ WEAR_EYES,            "<worn on eyes>      "},
  	{ WEAR_MISSILE_WIELD,   "<missile wielded>   "},
	{ WEAR_FLOATING,        "<floating>		     "},
	{ WEAR_OVER,            "<worn over body>	 "},
	{ WEAR_RESERVED,        "_reserved_" },
	{ WEAR_DISGUISE,        "<disguise>          "},
    { (size_t)-1, nullptr } // terminator	
};    

/*
 * Local functions.
 */
void	show_char_to_char_0	args( ( CHAR_DATA *victim, CHAR_DATA *ch ) );
void	show_char_to_char_1	args( ( CHAR_DATA *victim, CHAR_DATA *ch ) );
void	show_char_to_char	args( ( CHAR_DATA *list, CHAR_DATA *ch ) );
void	show_char_to_char	args( ( CHAR_DATA *list, CHAR_DATA *ch ) );
void	show_ships_to_char	args( ( SHIP_DATA *ship, CHAR_DATA *ch ) );
bool	check_blind		args( ( CHAR_DATA *ch ) );
void    show_condition          args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
int	get_race_from_name	args( ( const std::string& arg ) );
int	get_class_from_name	args( ( const std::string& arg ) );
//Similar Helpfile Snippet Declarations
sh_int str_similarity( const std::string& astr, const std::string& bstr );
sh_int str_prefix_level( const std::string& astr, const std::string& bstr );
void similar_help_files(CHAR_DATA *ch, const std::string& argument);

const std::string get_sex( CHAR_DATA *ch )
{
	switch( ch->sex )
	{
	  case 1:
	    return "male";
	  case 2:
	    return "female";
	  default:
	    return "undistinguished";
	}
}

/*
const std::string& get_disguise( CHAR_DATA *ch )
{
	if ( ( obj = get_eq_char( victim, WEAR_DISGUISE ) ) == NULL )
	  return ch->name;
	
	return obj->short_descr;

}
*/
int get_race_from_name( const std::string&arg )
{
  int iRace;

	 if ( arg.empty() )
	    return -1;

	 for ( iRace = 0; iRace < MAX_RACE; iRace++ )
	 {
	    if ( toupper((unsigned char)arg[0]) == toupper((unsigned char)race_table[iRace].race_name[0])
	    &&   !str_prefix( arg, race_table[iRace].race_name ) )
		break;
	 }
  if( iRace == MAX_RACE )
    return -1;
  return iRace;
}

int get_class_from_name( const std::string& arg )
{
  int iClass;
  
	if ( arg.empty() )
	   return -1;

  	for ( iClass = 0; iClass < MAX_ABILITY; iClass++ )
	{
	    if ( toupper((unsigned char)arg[0]) == toupper((unsigned char)ability_name[iClass][0])
	    &&   !str_prefix( arg, ability_name[iClass] ) )
		break;
	}
  if( iClass == MAX_ABILITY )
    return -1;
  return iClass;
}

const std::string format_obj_to_char( OBJ_DATA *obj, CHAR_DATA *ch, bool fShort )
{
    static std::string buf;

    buf.clear();
    if ( IS_OBJ_STAT(obj, ITEM_INVIS)     )   buf += "(Invis) "     ;
    if ( ( IS_AFFECTED(ch, AFF_DETECT_MAGIC) || IS_IMMORTAL(ch) )
	 && IS_OBJ_STAT(obj, ITEM_MAGIC)  )   buf += "&B(Blue Aura)&w "   ;
    if ( IS_OBJ_STAT(obj, ITEM_GLOW)      )   buf += "(Glowing) "   ;
    if ( IS_OBJ_STAT(obj, ITEM_HUM)       )   buf += "(Humming) "   ;
    if ( IS_OBJ_STAT(obj, ITEM_HIDDEN)	  )   buf += "(Hidden) "	  ;
    if ( IS_OBJ_STAT(obj, ITEM_BURRIED)	  )   buf += "(Burried) "	  ;
    if ( IS_IMMORTAL(ch) && IS_OBJ_STAT(obj, ITEM_PROTOTYPE) ) buf += "(PROTO) "	  ;
   if( ( IS_AFFECTED( ch, AFF_DETECTTRAPS ) || (!IS_NPC(ch) && BV_IS_SET( ch->act, PLR_HOLYLIGHT )) ) && is_trapped( obj ) )
        buf += "(Trap) ";

    if ( fShort )
    {
	if ( obj->short_descr )
	    buf += obj->short_descr;
    }
    else
    {
	if ( obj->description )
	    buf += obj->description;
    }

    return buf;
}


/*
 * Some increasingly freaky halucinated objects		-Thoric
 */
std::string halucinated_object( int ms, bool fShort )
{
    int sms = URANGE( 1, (ms+10)/5, 20 );

    if ( fShort )
    switch( number_range( 6-URANGE(1,sms/2,5), sms ) )
    {
	case  1: return "a sword";
	case  2: return "a stick";
	case  3: return "something shiny";
	case  4: return "something";
	case  5: return "something interesting";
	case  6: return "something colorful";
	case  7: return "something that looks cool";
	case  8: return "a nifty thing";
	case  9: return "a cloak of flowing colors";
	case 10: return "a mystical flaming sword";
	case 11: return "a swarm of insects";
	case 12: return "a deathbane";
	case 13: return "a figment of your imagination";
	case 14: return "your gravestone";
	case 15: return "the long lost boots of Ranger Thoric";
	case 16: return "a glowing tome of arcane knowledge";
	case 17: return "a long sought secret";
	case 18: return "the meaning of it all";
	case 19: return "the answer";
	case 20: return "the key to life, the universe and everything";
    }
    switch( number_range( 6-URANGE(1,sms/2,5), sms ) )
    {
	case  1: return "A nice looking sword catches your eye.";
	case  2: return "The ground is covered in small sticks.";
	case  3: return "Something shiny catches your eye.";
	case  4: return "Something catches your attention.";
	case  5: return "Something interesting catches your eye.";
	case  6: return "Something colorful flows by.";
	case  7: return "Something that looks cool calls out to you.";
	case  8: return "A nifty thing of great importance stands here.";
	case  9: return "A cloak of flowing colors asks you to wear it.";
	case 10: return "A mystical flaming sword awaits your grasp.";
	case 11: return "A swarm of insects buzzes in your face!";
	case 12: return "The extremely rare Deathbane lies at your feet.";
	case 13: return "A figment of your imagination is at your command.";
	case 14: return "You notice a gravestone here... upon closer examination, it reads your name.";
	case 15: return "The long lost boots of Ranger Thoric lie off to the side.";
	case 16: return "A glowing tome of arcane knowledge hovers in the air before you.";
	case 17: return "A long sought secret of all mankind is now clear to you.";
	case 18: return "The meaning of it all, so simple, so clear... of course!";
	case 19: return "The answer.  One.  It's always been One.";
	case 20: return "The key to life, the universe and everything awaits your hand.";
    }
    return "Whoa!!!";
}


/*
 * Show a list to a character.
 * Can coalesce duplicated items.
 */
struct ShowEntry
{
    std::string text;
    int count;
    int item_type;
};

void show_list_to_char( OBJ_DATA *list, CHAR_DATA *ch, bool fShort, bool fShowNothing )
{
    struct ShowEntry
    {
        std::string text;
        int count;
        int item_type;
    };

    OBJ_DATA *obj;
    int count, offcount, tmp, ms, cnt;
    bool fCombine;

    if ( !ch || !ch->desc )
        return;

    /*
     * if there's no list... then don't do all this crap!  -Thoric
     */
    if ( !list )
    {
        if ( fShowNothing )
        {
            if ( IS_NPC(ch) || BV_IS_SET(ch->act, PLR_COMBINE) )
                send_to_char( "     ", ch );
            send_to_char( "Nothing.\n", ch );
        }
        return;
    }

    /*
     * Count objects.
     */
    count = 0;
    for ( obj = list; obj; obj = obj->next_content )
        count++;

    ms = ( ch->mental_state ? ch->mental_state : 1 )
        * ( ( IS_NPC(ch) || !ch->pcdata ) ? 1 :
            ( ch->pcdata->condition[COND_DRUNK]
                ? ( ch->pcdata->condition[COND_DRUNK] / 12 )
                : 1 ) );

    /*
     * If not mentally stable...
     */
    if ( abs(ms) > 40 )
    {
        offcount = URANGE( -(count), (count * ms) / 100, count * 2 );
        if ( offcount < 0 )
            offcount += number_range( 0, abs(offcount) );
        else if ( offcount > 0 )
            offcount -= number_range( 0, offcount );
    }
    else
        offcount = 0;

    if ( count + offcount <= 0 )
    {
        if ( fShowNothing )
        {
            if ( IS_NPC(ch) || BV_IS_SET(ch->act, PLR_COMBINE) )
                send_to_char( "     ", ch );
            send_to_char( "Nothing.\n", ch );
        }
        return;
    }

    std::vector<ShowEntry> show;
    show.reserve( count + ( ( offcount > 0 ) ? offcount : 0 ) );

    tmp = ( offcount > 0 ) ? offcount : 0;
    cnt = 0;

    /*
     * Format the list of objects.
     */
    for ( obj = list; obj; obj = obj->next_content )
    {
        if ( offcount < 0 && ++cnt > ( count + offcount ) )
            break;

        if ( tmp > 0 && number_bits(1) == 0 )
        {
            show.push_back( { halucinated_object( ms, fShort ), 1,
                              number_range( ITEM_LIGHT, ITEM_BOOK ) } );
            --tmp;
        }

        if ( obj->wear_loc == WEAR_NONE
        &&   can_see_obj( ch, obj )
        &&   ( ( obj->description && obj->description[0] != '\0' )
            || ( BV_IS_SET(ch->act, PLR_HOLYLIGHT) || IS_NPC(ch) ) )
        &&   ( obj->item_type != ITEM_TRAP || IS_AFFECTED(ch, AFF_DETECTTRAPS) ) )
        {
            std::string pstrShow = format_obj_to_char( obj, ch, fShort );
            fCombine = FALSE;

            if ( IS_NPC(ch) || BV_IS_SET(ch->act, PLR_COMBINE) )
            {
                /*
                 * Look for duplicates, case sensitive.
                 * Matches tend to be near end so run loop backwards.
                 */
                for ( int iShow = static_cast<int>( show.size() ) - 1; iShow >= 0; --iShow )
                {
                    if ( show[iShow].text == pstrShow )
                    {
                        show[iShow].count += obj->count;
                        fCombine = TRUE;
                        break;
                    }
                }
            }

            /*
             * Couldn't combine, or didn't want to.
             */
            if ( !fCombine )
            {
                show.push_back( { pstrShow, obj->count, obj->item_type } );
            }
        }
    }

    while ( tmp > 0 )
    {
        show.push_back( { halucinated_object( ms, fShort ), 1,
                          number_range( ITEM_LIGHT, ITEM_BOOK ) } );
        --tmp;
    }

    /*
     * Output the formatted list. -Color support by Thoric
     */
    for ( const auto &entry : show )
    {
        switch ( entry.item_type )
        {
            default:
                set_char_color( AT_OBJECT, ch );
                break;
            case ITEM_BLOOD:
                set_char_color( AT_BLOOD, ch );
                break;
            case ITEM_MONEY:
            case ITEM_TREASURE:
                set_char_color( AT_YELLOW, ch );
                break;
            case ITEM_FOOD:
                set_char_color( AT_HUNGRY, ch );
                break;
            case ITEM_DRINK_CON:
            case ITEM_FOUNTAIN:
                set_char_color( AT_THIRSTY, ch );
                break;
            case ITEM_FIRE:
                set_char_color( AT_FIRE, ch );
                break;
            case ITEM_SCROLL:
            case ITEM_WAND:
            case ITEM_STAFF:
                set_char_color( AT_MAGIC, ch );
                break;
        }

        if ( fShowNothing )
            send_to_char( "     ", ch );

        send_to_char( entry.text, ch );

        if ( entry.count != 1 )
            ch_printf( ch, " (%d)", entry.count );

        send_to_char( "\n", ch );
    }

    if ( fShowNothing && show.empty() )
    {
        if ( IS_NPC(ch) || BV_IS_SET(ch->act, PLR_COMBINE) )
            send_to_char( "     ", ch );
        send_to_char( "Nothing.\n", ch );
    }
}


static const char *safe_pers( CHAR_DATA *victim, CHAR_DATA *ch )
{
    if ( !victim )
        return "";
    if ( !ch )
        return IS_NPC( victim )
            ? (victim->short_descr ? victim->short_descr : (victim->name ? victim->name : ""))
            : (victim->name ? victim->name : "");
    if ( !can_see( ch, victim ) )
        return IS_IMMORTAL( victim ) ? "A Great One" : "someone";
    if ( IS_NPC( victim ) )
        return victim->short_descr ? victim->short_descr : (victim->name ? victim->name : "");
    const char *name = victim->name ? victim->name : "";
    const char *title = (victim->pcdata && victim->pcdata->title) ? victim->pcdata->title : NULL;
    if ( get_trust( ch ) <= LEVEL_IMMORTAL && title != NULL && victim->name != NULL )
    {
        if ( !nifty_is_name( victim->name, title ) )
            return title;
    }
    return name;
}

/*
 * Show fancy descriptions for certain spell affects		-Thoric
 */
void show_visible_affects_to_char( CHAR_DATA *victim, CHAR_DATA *ch )
{
    std::string buf;

    if ( IS_AFFECTED(victim, AFF_CHARM)       )
    {
	set_char_color( AT_MAGIC, ch );
	ch_printf( ch, "%s looks ahead free of expression.\n",
	    IS_NPC( victim ) ? capitalize(victim->short_descr ? victim->short_descr : "").c_str() : (victim->name ? victim->name : "") );
    }
    if ( !IS_NPC(victim) && !victim->desc
    &&    victim->switched && IS_AFFECTED(victim->switched, AFF_POSSESS) )
    {
	set_char_color( AT_MAGIC, ch );
	buf = safe_pers( victim, ch );
	buf += " appears to be in a deep trance...\n";
	send_to_char( buf, ch );
    }
}

void show_char_to_char_0( CHAR_DATA *victim, CHAR_DATA *ch )
{
    std::string buf, buf1, message;

    if ( !ch || !victim )
        return;

    if ( IS_NPC(victim) )
      buf += " ";
      
    if ( !IS_NPC(victim) && !victim->desc )
    {
	if ( !victim->switched )		buf += "(Link Dead) ";
	else
	if ( !IS_AFFECTED(victim->switched, AFF_POSSESS) )
						buf += "(Switched) ";
    }
    if ( !IS_NPC(victim)
    && BV_IS_SET(victim->act, PLR_AFK) )		buf += "[AFK] ";        

    if ( (!IS_NPC(victim) && BV_IS_SET(victim->act, PLR_WIZINVIS))
      || (IS_NPC(victim) && BV_IS_SET(victim->act, ACT_MOBINVIS)) ) 
    {
        if (!IS_NPC(victim))
            buf1 = str_printf( "(Invis %d) ", victim->pcdata ? victim->pcdata->wizinvis : 0);
        else 
            buf1 = str_printf("(Mobinvis %d) ", victim->mobinvis);
	buf += buf1;
    }
    if ( IS_AFFECTED(victim, AFF_INVISIBLE)   ) buf += "(Invis) "      ;
    if ( IS_AFFECTED(victim, AFF_HIDE)        ) buf += "(Stealth) "       ;
    if ( IS_AFFECTED(victim, AFF_PASS_DOOR)   ) buf += "(Translucent) ";
    if ( IS_AFFECTED(victim, AFF_FAERIE_FIRE) ) buf += "&P(Pink Aura)&w "  ;
    if ( IS_EVIL(victim)
    &&   IS_AFFECTED(ch, AFF_DETECT_EVIL)     ) buf += "&R(Red Aura)&w "   ;
    if ( ( victim->mana > 10 )
    &&   ( IS_AFFECTED( ch , AFF_DETECT_MAGIC ) || IS_IMMORTAL( ch ) ) )
                                                 buf += "&B(Blue Aura)&w "  ;   
    if ( !IS_NPC(victim) && BV_IS_SET(victim->act, PLR_LITTERBUG  ) )
						buf += "(LITTERBUG) "  ;
    if ( IS_NPC(victim) && IS_IMMORTAL(ch)
	 && BV_IS_SET(victim->act, ACT_PROTOTYPE) ) buf += "(PROTO) " ;
    if ( victim->desc && victim->desc->connected == CON_EDITING )
						buf += "(Writing) " ;

    set_char_color( AT_PERSON, ch );
    if ( victim->position == victim->defposition && victim->long_descr && victim->long_descr[0] != '\0' )
    {
	buf += victim->long_descr;
	send_to_char( buf, ch );
	show_visible_affects_to_char( victim, ch );
	return;
    }
    
    if ( !IS_NPC(victim) && (IS_NPC(ch) || !BV_IS_SET(ch->act, PLR_BRIEF)) && victim->pcdata && victim->pcdata->title )
	    buf += victim->pcdata->title;
    else
        buf += safe_pers( victim, ch );  
    
    switch ( victim->position )
    {
    case POS_DEAD:     buf += " is DEAD!!";			break;
    case POS_MORTAL:   buf += " is mortally wounded.";		break;
    case POS_INCAP:    buf += " is incapacitated.";		break;
    case POS_STUNNED:  buf += " is lying here stunned.";	break;
    case POS_SLEEPING: 
	if (victim->on != NULL)
	{
	    const char *on_desc = victim->on->short_descr ? victim->on->short_descr : "something";
	    if (victim->on->value[2] == SLEEP_AT)
  	    {
		message = str_printf(" is sleeping at %s",
		    on_desc);
              if( ((ch->position < POS_FIGHTING) && (ch->position > POS_STUNNED)) 
              && ch->on && (ch->on == victim->on ) )
              	message += " with you";
              message += ".";
	      buf += message;
	    }
	    else if (victim->on->value[2] == SLEEP_ON)
	    {
		message = str_printf(" is sleeping on %s",
		    on_desc); 
              if( ((ch->position < POS_FIGHTING) && (ch->position > POS_STUNNED)) 
              && ch->on && (ch->on == victim->on ) )
              	message += " with you";
              message += ".";
              buf += message;
	    }
	    else
	    {
		message = str_printf(" is sleeping in %s",
		    on_desc);
              if( ((ch->position < POS_FIGHTING) && (ch->position > POS_STUNNED)) 
              && ch->on && (ch->on == victim->on ) )
              	message += " with you";
              message += ".";
              buf += message;
	    }
	}
	else 
	{
         if (ch->position == POS_SITTING
         ||  ch->position == POS_RESTING )
            buf += " is sleeping nearby." ;
	 else
            buf += " is deep in slumber here.";
        }
        break;
    case POS_RESTING:  
        if (victim->on != NULL)
	{
            const char *on_desc = victim->on->short_descr ? victim->on->short_descr : "something";
            if (victim->on->value[2] == REST_AT)
            {
                message = str_printf(" is resting at %s",
                    on_desc);
              if( ((ch->position < POS_FIGHTING) && (ch->position > POS_STUNNED)) 
              && ch->on && (ch->on == victim->on ) )
              	message += " with you";
              message += ".";
              buf += message;
            }
            else if (victim->on->value[2] == REST_ON)
            {
                message = str_printf(" is resting on %s",
                    on_desc);
              if( ((ch->position < POS_FIGHTING) && (ch->position > POS_STUNNED)) 
              && ch->on && (ch->on == victim->on ) )
              	message += " with you";
              message += ".";
              buf += message;
            }
            else 
            {
                message = str_printf(" is resting in %s",
                    on_desc);
              if( ((ch->position < POS_FIGHTING) && (ch->position > POS_STUNNED)) 
              && ch->on && (ch->on == victim->on ) )
              	message += " with you";
              message += ".";
              buf += message;
            }
	}
       else
       {
        if (ch->position == POS_RESTING)
            buf += " is sprawled out alongside you." ;
        else
	if (ch->position == POS_MOUNTED)
	    buf += " is sprawled out at the foot of your mount." ;
	else
            buf += " is sprawled out here." ;
       }
        break;
    case POS_SITTING:  
        if (victim->on != NULL)
        {
            const char *on_desc = victim->on->short_descr ? victim->on->short_descr : "something";
            if (victim->on->value[2] == SIT_AT)
            {
                message = str_printf(" is sitting at %s",
                    on_desc);
              if( (ch->position == POS_SITTING) 
              && ch->on && (ch->on == victim->on ) )
              	message += " with you";
              message += ".";
              buf += message;
            }
            else if (victim->on->value[2] == SIT_ON)
            {
                message = str_printf(" is sitting on %s",
                    on_desc);
              if( (ch->position == POS_SITTING) 
              && ch->on && (ch->on == victim->on ) )
              	message += " with you";
              message += ".";
              buf += message;
            }
            else
            {
                message = str_printf(" is sitting in %s",
                    on_desc);
              if( (ch->position == POS_SITTING) 
              	&& ch->on && (ch->on == victim->on ) )
              	message += " with you";
              message += ".";
              buf += message;
            }
        }
	else
	{
         if (ch->position == POS_SITTING)
            buf += " sits here with you." ;
         else
         if (ch->position == POS_RESTING)
            buf += " sits nearby as you lie around." ;
         else
            buf += " sits upright here." ;
        }
        break;
    case POS_STANDING:
	if ( IS_IMMORTAL(victim) )
            buf += " is here before you." ;
	else
        if ( victim->in_room && ( victim->in_room->sector_type == SECT_UNDERWATER )
        && !IS_AFFECTED(victim, AFF_AQUA_BREATH) && !IS_NPC(victim) )
            buf += " is drowning here." ;
	else
	if ( victim->in_room && victim->in_room->sector_type == SECT_UNDERWATER )
            buf += " is here in the water." ;
	else
	if ( victim->in_room && ( victim->in_room->sector_type == SECT_OCEANFLOOR )
	&& !IS_AFFECTED(victim, AFF_AQUA_BREATH) && !IS_NPC(victim) )
	    buf += " is drowning here." ;
	else
	if ( victim->in_room && victim->in_room->sector_type == SECT_OCEANFLOOR )
	    buf += " is standing here in the water." ;
	else
	if ( IS_AFFECTED(victim, AFF_FLOATING)
        || IS_AFFECTED(victim, AFF_FLYING) )
          buf += " is hovering here." ;
        else
          buf += " is standing here." ;
        break;
    case POS_SHOVE:    buf += " is being shoved around." ;	break;
    case POS_DRAG:     buf += " is being dragged around." ;	break;
    case POS_MOUNTED:
	buf += " is here, upon " ;
	if ( !victim->mount )
	    buf += "thin air???" ;
	else
	if ( victim->mount == ch )
	    buf += "your back." ;
	else
	if ( victim->in_room == victim->mount->in_room )
	{
	    buf += safe_pers( victim->mount, ch );
	    buf += ".";
	}
	else
	    buf += "someone who left??" ;
	break;
    case POS_FIGHTING:
	buf += " is here, fighting " ;
	if ( !victim->fighting )
	    buf += "thin air???" ;
	else if ( who_fighting( victim ) == ch )
	    buf += "YOU!" ;
	else if ( victim->fighting->who && victim->in_room == victim->fighting->who->in_room )
	{
	    buf += safe_pers( victim->fighting->who, ch );
	    buf += ".";
	}
	else
	    buf += "someone who left??" ;
	break;
    }

    buf += "\n";
    if ( !buf.empty() )
        buf[0] = UPPER(buf[0]);
    send_to_char( buf, ch );
    show_visible_affects_to_char( victim, ch );
    return;
}



void show_char_to_char_1( CHAR_DATA *victim, CHAR_DATA *ch )
{
    OBJ_DATA *obj;
    int iWear;
    bool found;

    if ( can_see( victim, ch ) )
    {
    act( AT_ACTION, "$n looks at you.", ch, NULL, victim, TO_VICT    );
    act( AT_ACTION, "$n looks at $N.",  ch, NULL, victim, TO_NOTVICT );
    }

    ch_printf( ch, "%s is a %s %s\n", safe_pers(victim, ch), get_sex( victim ).c_str(), get_flag_name(npc_race, victim->race, MAX_NPC_RACE) );

    if ( victim->description && victim->description[0] != '\0' )
    {
	send_to_char( victim->description, ch );
    }
    else
    {
    act( AT_PLAIN, "You see nothing special about $M.", ch, NULL, victim, TO_CHAR );
    }

    show_condition( ch, victim );

    found = FALSE;

   if( ( (obj = get_eq_char( victim, WEAR_OVER ) ) == NULL ) || obj->value[2] == 0 || IS_GOD(ch) )
   {
    for ( iWear = 0; iWear < MAX_WEAR; iWear++ )
    {
	if ( ( obj = get_eq_char( victim, iWear ) ) != NULL
	&&   can_see_obj( ch, obj ) && 
	( ( obj->description && obj->description[0] != '\0' ) || ( BV_IS_SET(ch->act, PLR_HOLYLIGHT) || IS_NPC(ch) ) ) )
	{
	    if ( !found )
	    {
		send_to_char( "\n", ch );
		act( AT_PLAIN, "$N is using:", ch, NULL, victim, TO_CHAR );
		found = TRUE;
	    }
	    send_to_char( get_flag_name(where_name, iWear, WEAR_MAX), ch );
	    send_to_char( format_obj_to_char( obj, ch, TRUE ), ch );
	    send_to_char( "\n", ch );
	}
    }
   }
   else
   {
	    send_to_char( get_flag_name(where_name, WEAR_OVER, WEAR_MAX), ch );
	    send_to_char( format_obj_to_char( obj, ch, TRUE ), ch );
	    send_to_char( "\n", ch );
   }   	
    /*
     * Crash fix here by Thoric
     */
    if ( IS_NPC(ch) || !ch->pcdata || victim == ch )
      return;

    if( IS_IMMORTAL(victim) && (victim->top_level > ch->top_level) )
        return;

    if ( number_percent( ) < ch->pcdata->learned[gsn_peek] )
    {
	send_to_char( "\nYou peek at the inventory:\n", ch );
	show_list_to_char( victim->first_carrying, ch, TRUE, TRUE );
	learn_from_success( ch, gsn_peek );
    }

    return;
}


void show_char_to_char( CHAR_DATA *list, CHAR_DATA *ch )
{
    CHAR_DATA *rch;

    for ( rch = list; rch; rch = rch->next_in_room )
    {
	if ( rch == ch )
	    continue;

	if ( can_see( ch, rch ) )
	{
	    show_char_to_char_0( rch, ch );
	}
	else if ( rch->race == RACE_DEFEL )
	{
         if ( !IS_AFFECTED(rch, AFF_INVISIBLE)
         &&   !BV_IS_SET(rch->act, PLR_WIZINVIS) )
         {
           set_char_color( AT_BLOOD, ch );
	   send_to_char( "You see a pair of red eyes staring back at you.\n", ch );	
	 }
	}
	else if ( room_is_dark( ch->in_room )
	&&        IS_AFFECTED(ch, AFF_INFRARED ) )
	{
	    set_char_color( AT_BLOOD, ch );
	    send_to_char( "The red form of a living creature is here.\n", ch );
	}
    }

    return;
}

void show_ships_to_char( SHIP_DATA *ship, CHAR_DATA *ch )
{
    while ( ship )
    {
        ch_printf( ch, "&C%-35s     ", ship->name ? ship->name : "(unnamed)" );
        ship = ship->next_in_room;
        if ( ship )
        {
            ch_printf( ch, "%-35s", ship->name ? ship->name : "(unnamed)" );
            ship = ship->next_in_room;
        }
        send_to_char( "\n&w", ch );
    }
}



bool check_blind( CHAR_DATA *ch )
{
    if ( !IS_NPC(ch) && BV_IS_SET(ch->act, PLR_HOLYLIGHT) )
	return TRUE;
	
    if ( IS_AFFECTED(ch, AFF_TRUESIGHT) )
      return TRUE;

    if ( IS_AFFECTED(ch, AFF_BLIND) )
    {
	send_to_char( "You can't see a thing!\n", ch );
	return FALSE;
    }

    return TRUE;
}

/*
 * Returns classical DIKU door direction based on text in arg	-Thoric
 */
int get_door( const std::string& arg )
{
    int door;

	 if ( !str_cmp( arg, "n"  ) || !str_cmp( arg, "north"	  ) ) door = 0;
    else if ( !str_cmp( arg, "e"  ) || !str_cmp( arg, "east"	  ) ) door = 1;
    else if ( !str_cmp( arg, "s"  ) || !str_cmp( arg, "south"	  ) ) door = 2;
    else if ( !str_cmp( arg, "w"  ) || !str_cmp( arg, "west"	  ) ) door = 3;
    else if ( !str_cmp( arg, "u"  ) || !str_cmp( arg, "up"	  ) ) door = 4;
    else if ( !str_cmp( arg, "d"  ) || !str_cmp( arg, "down"	  ) ) door = 5;
    else if ( !str_cmp( arg, "ne" ) || !str_cmp( arg, "northeast" ) ) door = 6;
    else if ( !str_cmp( arg, "nw" ) || !str_cmp( arg, "northwest" ) ) door = 7;
    else if ( !str_cmp( arg, "se" ) || !str_cmp( arg, "southeast" ) ) door = 8;
    else if ( !str_cmp( arg, "sw" ) || !str_cmp( arg, "southwest" ) ) door = 9;
    else door = -1;
    return door;
}

static void show_room_viewport(CHAR_DATA *ch, ROOM_INDEX_DATA *to_room)
{
    if (!ch || !ch->desc || !to_room || to_room == ch->in_room)
        return;

    if (!IS_NPC(ch)
        && !BV_IS_SET(ch->act, PLR_HOLYLIGHT)
        && !IS_AFFECTED(ch, AFF_TRUESIGHT)
        && room_is_dark(to_room))
    {
        set_char_color(AT_DGREY, ch);
        send_to_char("It is pitch black ... \n", ch);
        for (CHAR_DATA *rch = to_room->first_person; rch; rch = rch->next_in_room)
        {
            if (rch == ch)
                continue;
            if (can_see(ch, rch))
                show_char_to_char_0(rch, ch);
            else if (rch->race == RACE_DEFEL
                && !IS_AFFECTED(rch, AFF_INVISIBLE)
                && !BV_IS_SET(rch->act, PLR_WIZINVIS))
            {
                set_char_color(AT_BLOOD, ch);
                send_to_char("You see a pair of red eyes staring back at you.\n", ch);
            }
            else if (IS_AFFECTED(ch, AFF_INFRARED))
            {
                set_char_color(AT_BLOOD, ch);
                send_to_char("The red form of a living creature is here.\n", ch);
            }
        }
        return;
    }

    set_char_color(AT_RMNAME, ch);
    send_to_char(to_room->name ? to_room->name : "", ch);
    send_to_char(" ", ch);

    if (!ch->desc->original && get_trust(ch) >= LEVEL_IMMORTAL)
    {
        if (BV_IS_SET(ch->act, PLR_ROOMVNUM))
        {
            set_char_color(AT_BLUE, ch);
            ch_printf(ch, "{%d}", to_room->vnum);
        }
        if (ch->pcdata && BV_IS_SET(ch->pcdata->flags, PCFLAG_ROOM))
        {
            set_char_color(AT_CYAN, ch);
            send_to_char("[", ch);
            send_to_char(bitset_to_string(to_room->room_flags, r_flags), ch);
            send_to_char("]", ch);
        }
    }

    send_to_char("\n", ch);
    set_char_color(AT_RMDESC, ch);

    if (BV_IS_SET(to_room->room_flags, ROOM_CAN_LAND))
        send_to_char("&GYou can rent ships here. ( Type rent )&R&W\n", ch);

    if (is_bus_stop(to_room->vnum))
        send_to_char("&GA Serin shuttle picks up passengers here. ( Type findserin )&R&W\n", ch);

    if (!IS_NPC(ch) && BV_IS_SET(ch->act, PLR_AUTOEXIT))
    {
        std::string exits_buf = "Obvious exits:\n";
        bool found = FALSE;
        set_char_color(AT_EXITS, ch);
        for (EXIT_DATA *pexit = to_room->first_exit; pexit; pexit = pexit->next)
        {
            if (pexit->to_room && !BV_IS_SET(pexit->exit_info, EXFLAG_HIDDEN))
            {
                const char *dir_str = (pexit->vdir >= 0 && pexit->vdir <= MAX_DIR + 1)
                    ? dir_name[pexit->vdir] : "none";
                const char *room_name = pexit->to_room->name ? pexit->to_room->name : "";
                found = TRUE;
                if (BV_IS_SET(pexit->exit_info, EXFLAG_CLOSED))
                {
                    exits_buf += str_printf("%-5s - (closed)\n",
                        capitalize(dir_str).c_str());
                }
                else if (BV_IS_SET(pexit->exit_info, EXFLAG_WINDOW))
                {
                    exits_buf += str_printf("%-5s - (window)\n",
                        capitalize(dir_str).c_str());
                }
                else if (BV_IS_SET(pexit->exit_info, EXFLAG_xAUTO))
                {
                    const char *kw = (pexit->keyword && pexit->keyword[0] != '\0')
                        ? pexit->keyword : dir_str;
                    exits_buf += str_printf("%-5s - %s\n",
                        capitalize(kw).c_str(),
                        room_is_dark(pexit->to_room) ? "Too dark to tell" : room_name);
                }
                else
                {
                    exits_buf += str_printf("%-5s - %s\n",
                        capitalize(dir_str).c_str(),
                        room_is_dark(pexit->to_room) ? "Too dark to tell" : room_name);
                }
            }
        }
        if (!found)
            exits_buf += "None.\n";
        send_to_char(exits_buf, ch);
    }

    show_ships_to_char(to_room->first_ship, ch);

    show_list_to_char(to_room->first_content, ch, FALSE, FALSE);

    for (CHAR_DATA *rch = to_room->first_person; rch; rch = rch->next_in_room)
    {
        if (rch == ch)
            continue;
        if (can_see(ch, rch))
            show_char_to_char_0(rch, ch);
        else if (rch->race == RACE_DEFEL
            && !IS_AFFECTED(rch, AFF_INVISIBLE)
            && !BV_IS_SET(rch->act, PLR_WIZINVIS))
        {
            set_char_color(AT_BLOOD, ch);
            send_to_char("You see a pair of red eyes staring back at you.\n", ch);
        }
    }
}

void do_look_str(CHAR_DATA *ch, const std::string& argument_in)
{
    std::string argument = argument_in;
    std::string arg;
    std::string arg1;
    std::string arg2;
    std::string arg3;
    EXIT_DATA *pexit;
    CHAR_DATA *victim;
    OBJ_DATA *obj;
    ROOM_INDEX_DATA *original;
    char *pdesc; // Pointer for extra descs
    bool doexaprog;
    sh_int door;
    int number, cnt;
    SPACE_DATA *spaceobject;

    if (!ch || !ch->desc || !ch->in_room)
        return;

    if (ch->position < POS_SLEEPING)
    {
        send_to_char("You can't see anything but stars!\n", ch);
        return;
    }

    if (ch->position == POS_SLEEPING)
    {
        send_to_char("You can't see anything, you're sleeping!\n", ch);
        return;
    }

    if (!check_blind(ch))
        return;

    if (!IS_NPC(ch)
    &&  !BV_IS_SET(ch->act, PLR_HOLYLIGHT)
    &&  !IS_AFFECTED(ch, AFF_TRUESIGHT)
    &&  room_is_dark(ch->in_room))
    {
        set_char_color(AT_DGREY, ch);
        send_to_char("It is pitch black ... \n", ch);
        show_char_to_char(ch->in_room->first_person, ch);
        return;
    }

    argument = one_argument(argument, arg1);
    argument = one_argument(argument, arg2);
    argument = one_argument(argument, arg3);

    doexaprog = str_cmp("noprog", arg2) && str_cmp("noprog", arg3);

    if (arg1.empty() || !str_cmp(arg1, "auto"))
    {
        SHIP_DATA *ship;

        /* 'look' or 'look auto' */
        set_char_color(AT_RMNAME, ch);
        send_to_char(ch->in_room->name ? ch->in_room->name : "", ch);
        send_to_char(" ", ch);

        if (!ch->desc->original)
        {
            if ((get_trust(ch) >= LEVEL_IMMORTAL))
            {
                if (BV_IS_SET(ch->act, PLR_ROOMVNUM))
                {
                    set_char_color(AT_BLUE, ch);
                    send_to_char("{", ch);
                    ch_printf(ch, "%d", ch->in_room->vnum);
                    send_to_char("}", ch);
                }
                if (ch->pcdata && BV_IS_SET(ch->pcdata->flags, PCFLAG_ROOM))
                {
                    set_char_color(AT_CYAN, ch);
                    send_to_char("[", ch);
                    send_to_char(bitset_to_string(ch->in_room->room_flags, r_flags), ch);
                    send_to_char("]", ch);
                }
            }
        }

        send_to_char("\n", ch);
        set_char_color(AT_RMDESC, ch);

        if (arg1.empty()
        || (!IS_NPC(ch) && !BV_IS_SET(ch->act, PLR_BRIEF)))
            send_to_char(ch->in_room->description ? ch->in_room->description : "", ch);

        if (BV_IS_SET(ch->in_room->room_flags, ROOM_CAN_LAND))
            send_to_char("&GYou can rent ships here. ( Type rent )&R&W\n", ch);

        if (is_bus_stop(ch->in_room->vnum))
            send_to_char("&GA Serin shuttle picks up passengers here. ( Type findserin )&R&W\n", ch);

        if (!IS_NPC(ch) && BV_IS_SET(ch->act, PLR_AUTOEXIT))
            do_exits(ch, "");

        if (!IS_NPC(ch) && BV_IS_SET(ch->act, PLR_AUTOMAP))
            show_room_map(ch);

        show_ships_to_char(ch->in_room->first_ship, ch);
        show_list_to_char(ch->in_room->first_content, ch, FALSE, FALSE);
        show_char_to_char(ch->in_room->first_person, ch);

        if (str_cmp(arg1, "auto"))
            if ((ship = ship_from_cockpit(ch->game, ch->in_room->vnum)) != NULL)
            {
                set_char_color(AT_WHITE, ch);
                ch_printf(ch, "\nThrough the transparisteel windows you see:\n");

                if (ship->location || ship->shipstate == SHIP_LANDED)
                {
                    ROOM_INDEX_DATA *to_room;

                    if ((to_room = get_room_index(ship->location)) != NULL)
                    {
                        ch_printf(ch, "\n");
                        show_room_viewport(ch, to_room);
                    }
                    else
                        ch_printf(ch, "no room?\n");
                }
                else if (ship->spaceobject)
                {
                    SHIP_DATA *target;

                    GameContext *ctx = resolve_game_context(ch->game);
                    set_char_color(AT_GREEN, ch);
                    for (spaceobject = ctx->first_spaceobject; spaceobject; spaceobject = spaceobject->next)
                        if (space_in_range(ship, spaceobject) && spaceobject->name && str_cmp(spaceobject->name, ""))
                            ch_printf(ch, "%s\n", spaceobject->name);

                    {
                        long long ship_sensor = ship->mod ? ship->mod->sensor : ship->sensor;
                        for (target = ctx->first_ship; target; target = target->next)
                        {
                            if (target != ship && target->spaceobject)
                            {
                                long long tclass = (long long)(target->shipclass == SHIP_DEBRIS ? 2 : target->shipclass);
                                double range1 = 100.0 * (double)(ship_sensor + 10LL) * (double)(tclass + 1LL);
                                double range2 = 100.0 * (double)(ship_sensor + 10LL) * (double)(tclass + 3LL);
                                double dx = fabs((double)target->vx - (double)ship->vx);
                                double dy = fabs((double)target->vy - (double)ship->vy);
                                double dz = fabs((double)target->vz - (double)ship->vz);

                                if (!isfinite(dx) || !isfinite(dy) || !isfinite(dz))
                                    continue;

                                if (dx < range1 && dy < range1 && dz < range1)
                                {
                                    ch_printf(ch, "%s    %.0f %.0f %.0f\n",
                                        target->name ? target->name : "",
                                        (target->vx - ship->vx),
                                        (target->vy - ship->vy),
                                        (target->vz - ship->vz));
                                }
                                else if (dx < range2 && dy < range2 && dz < range2)
                                {
                                    if (target->shipclass == FIGHTER_SHIP)
                                        ch_printf(ch, "A small metallic mass    %.0f %.0f %.0f\n",
                                            (target->vx - ship->vx),
                                            (target->vy - ship->vy),
                                            (target->vz - ship->vz));
                                    if (target->shipclass == MIDSIZE_SHIP)
                                        ch_printf(ch, "A goodsize metallic mass    %.0f %.0f %.0f\n",
                                            (target->vx - ship->vx),
                                            (target->vy - ship->vy),
                                            (target->vz - ship->vz));
                                    if (target->shipclass == SHIP_DEBRIS)
                                        ch_printf(ch, "scattered metallic reflections    %.0f %.0f %.0f\n",
                                            (target->vx - ship->vx),
                                            (target->vy - ship->vy),
                                            (target->vz - ship->vz));
                                    else if (target->shipclass >= CAPITAL_SHIP)
                                        ch_printf(ch, "A huge metallic mass    %.0f %.0f %.0f\n",
                                            (target->vx - ship->vx),
                                            (target->vy - ship->vy),
                                            (target->vz - ship->vz));
                                }
                            }
                        }
                    }
                    ch_printf(ch, "\n");
                }
            }

        return;
    }

    if (!str_cmp(arg1, "under"))
    {
        int count;

        /* 'look under' */
        if (arg2.empty())
        {
            send_to_char("Look beneath what?\n", ch);
            return;
        }

        if ((obj = get_obj_here(ch, arg2)) == NULL)
        {
            send_to_char("You do not see that here.\n", ch);
            return;
        }
        if (ch->carry_weight + obj->weight > can_carry_w(ch))
        {
            send_to_char("It's too heavy for you to look under.\n", ch);
            return;
        }
        count = obj->count;
        obj->count = 1;
        act(AT_PLAIN, "You lift $p and look beneath it:", ch, obj, NULL, TO_CHAR);
        act(AT_PLAIN, "$n lifts $p and looks beneath it:", ch, obj, NULL, TO_ROOM);
        obj->count = count;
        if (IS_OBJ_STAT(obj, ITEM_COVERING))
            show_list_to_char(obj->first_content, ch, TRUE, TRUE);
        else
            send_to_char("Nothing.\n", ch);
        if (doexaprog) oprog_examine_trigger(ch, obj);
        return;
    }

    if (!str_cmp(arg1, "i") || !str_cmp(arg1, "in"))
    {
        int count;

        /* 'look in' */
        if (arg2.empty())
        {
            send_to_char("Look in what?\n", ch);
            return;
        }

        if ((obj = get_obj_here(ch, arg2)) == NULL)
        {
            send_to_char("You do not see that here.\n", ch);
            return;
        }

        switch (obj->item_type)
        {
        default:
            send_to_char("That is not a container.\n", ch);
            break;

        case ITEM_DRINK_CON:
        {
            if (obj->value[1] <= 0)
            {
                send_to_char("It is empty.\n", ch);
                if (doexaprog) oprog_examine_trigger(ch, obj);
                break;
            }

            const char *liq_color = (obj->value[2] >= 0 && obj->value[2] < LIQ_MAX)
                ? liq_table[obj->value[2]].liq_color : "strange";

            ch_printf(ch, "It's %s full of a %s liquid.\n",
                obj->value[1] < obj->value[0] / 4 ? "less than" :
                obj->value[1] < 3 * obj->value[0] / 4 ? "about" : "more than",
                liq_color);

            if (doexaprog) oprog_examine_trigger(ch, obj);
            break;
        }

        case ITEM_PORTAL:
            for (pexit = ch->in_room->first_exit; pexit; pexit = pexit->next)
            {
                if (pexit->vdir == DIR_PORTAL
                &&  BV_IS_SET(pexit->exit_info, EXFLAG_PORTAL))
                {
                    if (!pexit->to_room)
                        continue;
                    if (room_is_private(ch, pexit->to_room)
                    &&  get_trust(ch) < ch->game->get_sysdata()->level_override_private)
                    {
                        set_char_color(AT_WHITE, ch);
                        send_to_char("That room is private buster!\n", ch);
                        return;
                    }
                    original = ch->in_room;
                    char_from_room(ch);
                    char_to_room(ch, pexit->to_room);
                    do_look_str(ch, std::string("auto"));
                    if (!char_died(ch))
                    {
                        char_from_room(ch);
                        char_to_room(ch, original);
                    }
                    return;
                }
            }
            send_to_char("You see a swirling chaos...\n", ch);
            break;

        case ITEM_CONTAINER:
        case ITEM_CORPSE_NPC:
        case ITEM_CORPSE_PC:
        case ITEM_DROID_CORPSE:
            if (IS_SET(obj->value[1], CONT_CLOSED))
            {
                send_to_char("It is closed.\n", ch);
                break;
            }

            count = obj->count;
            obj->count = 1;
            act(AT_PLAIN, "$p contains:", ch, obj, NULL, TO_CHAR);
            obj->count = count;
            show_list_to_char(obj->first_content, ch, TRUE, TRUE);
            if (doexaprog) oprog_examine_trigger(ch, obj);
            break;
        }
        return;
    }

    if ((pdesc = get_extra_descr(arg1, ch->in_room->first_extradesc)) != NULL)
    {
        send_to_char("\n", ch);
        send_to_char(pdesc, ch);
        return;
    }

    door = get_door(arg1);
    if ((pexit = find_door(ch, arg1, TRUE)) != NULL)
    {
        if (pexit->keyword)
        {
            if (BV_IS_SET(pexit->exit_info, EXFLAG_CLOSED)
            &&  !BV_IS_SET(pexit->exit_info, EXFLAG_WINDOW))
            {
                if (BV_IS_SET(pexit->exit_info, EXFLAG_SECRET)
                &&  door != -1)
                    send_to_char("Nothing special there.\n", ch);
                else
                    act(AT_PLAIN, "The $d is closed.", ch, NULL, pexit->keyword, TO_CHAR);
                return;
            }
            if (BV_IS_SET(pexit->exit_info, EXFLAG_BASHED))
                act(AT_RED, "The $d has been bashed from its hinges!", ch, NULL, pexit->keyword, TO_CHAR);
        }

        if (pexit->description && pexit->description[0] != '\0')
            send_to_char(pexit->description, ch);
        else
            send_to_char("Nothing special there.\n", ch);

        /*
         * Ability to look into the next room            -Thoric
         */
        if (pexit->to_room
        && (IS_AFFECTED(ch, AFF_SCRYING)
        ||  BV_IS_SET(pexit->exit_info, EXFLAG_xLOOK)
        ||  get_trust(ch) >= LEVEL_IMMORTAL))
        {
            if (!BV_IS_SET(pexit->exit_info, EXFLAG_xLOOK)
            &&  get_trust(ch) < LEVEL_IMMORTAL)
            {
                set_char_color(AT_MAGIC, ch);
                send_to_char("You attempt to scry...\n", ch);
                if (!IS_NPC(ch))
                {
                    int percent = 99;

                    if (number_percent() > percent)
                    {
                        send_to_char("You fail.\n", ch);
                        return;
                    }
                }
            }
            if (room_is_private(ch, pexit->to_room)
            &&  get_trust(ch) < ch->game->get_sysdata()->level_override_private)
            {
                set_char_color(AT_WHITE, ch);
                send_to_char("That room is private buster!\n", ch);
                return;
            }
            original = ch->in_room;
            if (pexit->distance > 1)
            {
                ROOM_INDEX_DATA *to_room;
                if ((to_room = generate_exit(ch->in_room, &pexit)) != NULL)
                {
                    char_from_room(ch);
                    char_to_room(ch, to_room);
                }
                else
                {
                    char_from_room(ch);
                    char_to_room(ch, pexit->to_room);
                }
            }
            else
            {
                char_from_room(ch);
                char_to_room(ch, pexit->to_room);
            }
            do_look_str(ch, std::string("auto"));
            char_from_room(ch);
            char_to_room(ch, original);
        }
        return;
    }
    else if (door != -1)
    {
        send_to_char("Nothing special there.\n", ch);
        return;
    }

    if ((victim = get_char_room(ch, arg1)) != NULL)
    {
        show_char_to_char_1(victim, ch);
        return;
    }

    number = number_argument(arg1, arg);
    cnt = 0;
    for (OBJ_DATA *list : {ch->last_carrying, ch->in_room->last_content})
    {
        for (obj = list; obj; obj = obj->prev_content)
        {
            if (!can_see_obj(ch, obj))
                continue;

            auto *prototype_desc = obj->pIndexData ? obj->pIndexData->first_extradesc : nullptr;
            pdesc = get_extra_descr(arg, obj->first_extradesc);
            if (!pdesc)
                pdesc = get_extra_descr(arg, prototype_desc);

            if (!pdesc && (!obj->name || !nifty_is_name_prefix(arg, obj->name)))
                continue;
            if ((cnt += obj->count) < number)
                continue;

            if (!pdesc && obj->name)
            {
                pdesc = get_extra_descr(obj->name, prototype_desc);
                if (!pdesc)
                    pdesc = get_extra_descr(obj->name, obj->first_extradesc);
            }

            send_to_char(pdesc ? pdesc : "You see nothing special.\r\n", ch);
            if (doexaprog)
                oprog_examine_trigger(ch, obj);
            return;
        }
    }

    send_to_char("You do not see that here.\n", ch);
    return;
}

void do_look(CHAR_DATA *ch, char *argument)
{
    do_look_str(ch, argument ? std::string(argument) : std::string());
}

void do_lookmap( CHAR_DATA *ch, char * )
{
    if ( !ch || !ch->desc || !ch->in_room || ch->position <= POS_SLEEPING || !check_blind( ch ) )
        return;
    if ( !IS_NPC(ch) && !BV_IS_SET(ch->act, PLR_HOLYLIGHT)
         && !IS_AFFECTED(ch, AFF_TRUESIGHT) && room_is_dark(ch->in_room) )
    {
        send_to_char( "It is pitch black ... \n", ch );
        return;
    }
    show_room_map( ch );
}

void show_condition( CHAR_DATA *ch, CHAR_DATA *victim )
{
    std::string buf;
    int percent;

    if( victim->max_hit > 0 )
        percent = ( int )( ( 100.0 * ( double )( victim->hit ) ) / ( double )( victim->max_hit ) );
    else
        percent = -1;


    buf = safe_pers(victim, ch);

    if ( (IS_NPC ( victim ) && BV_IS_SET( victim->act , ACT_DROID ) ) ||
         ( victim->race == RACE_DROID ) )
    {
    
         if ( percent >= 100 ) buf += " is in perfect condition.\n";
    else if ( percent >=  90 ) buf += " is slightly scratched.\n";
    else if ( percent >=  80 ) buf += " has a few scrapes.\n"     ;
    else if ( percent >=  70 ) buf += " has some dents.\n"         ;
    else if ( percent >=  60 ) buf += " has a couple holes in its plating.\n"    ;
    else if ( percent >=  50 ) buf += " has a many broken pieces.\n" ;
    else if ( percent >=  40 ) buf += " has many exposed circuits.\n"    ;
    else if ( percent >=  30 ) buf += " is leaking oil.\n"   ;
    else if ( percent >=  20 ) buf += " has smoke coming out of it.\n"       ;
    else if ( percent >=  10 ) buf += " is almost completely broken.\n"        ;
    else                       buf += " is about to EXPLODE.\n"              ;
    
    }
    else  
    { 
    
         if ( percent >= 100 ) buf += " is in perfect health.\n"  ;
    else if ( percent >=  90 ) buf += " is slightly scratched.\n" ;
    else if ( percent >=  80 ) buf += " has a few bruises.\n"     ;
    else if ( percent >=  70 ) buf += " has some cuts.\n"         ;
    else if ( percent >=  60 ) buf += " has several wounds.\n"    ;
    else if ( percent >=  50 ) buf += " has many nasty wounds.\n" ;
    else if ( percent >=  40 ) buf += " is bleeding freely.\n"    ;
    else if ( percent >=  30 ) buf += " is covered in blood.\n"   ;
    else if ( percent >=  20 ) buf += " is leaking guts.\n"       ;
    else if ( percent >=  10 ) buf += " is almost dead.\n"        ;
    else                       buf += " is DYING.\n"              ;
    
    }
    buf[0] = UPPER(buf[0]);
    send_to_char( buf, ch );
    return;
}

/* A much simpler version of look, this function will show you only
the condition of a mob or pc, or if used without an argument, the
same you would see if you enter the room and have config +brief.
-- Narn, winter '96
*/
void do_glance( CHAR_DATA *ch, char *argument )
{
  std::string arg1;
  CHAR_DATA *victim;
  FLAG_SET save_act;

  if ( !ch->desc )
    return;

  if ( ch->position < POS_SLEEPING )
  {
    send_to_char( "You can't see anything but stars!\n", ch );
    return;
  }

  if ( ch->position == POS_SLEEPING )
  {
    send_to_char( "You can't see anything, you're sleeping!\n", ch );
    return;
  }

  if ( !check_blind( ch ) )
    return;

  one_argument( argument, arg1 );

  if ( arg1.empty() )
  {
    save_act = ch->act;
    BV_SET_BIT( ch->act, PLR_BRIEF );
    do_look( ch, "auto" );
    ch->act = save_act;
    return;
  }

  if ( ( victim = get_char_room( ch, arg1 ) ) == NULL )
  {
    send_to_char( "They're not here.", ch );
    return;
  }
  else
  {
    if ( can_see( victim, ch ) )
    {
      act( AT_ACTION, "$n glances at you.", ch, NULL, victim, TO_VICT    );
      act( AT_ACTION, "$n glances at $N.",  ch, NULL, victim, TO_NOTVICT );
    }

    show_condition( ch, victim );
    return;
  }

  return;
}


void do_examine( CHAR_DATA *ch, char *argument )
{
    std::string buf;
    std::string arg;
    OBJ_DATA *obj;
    BOARD_DATA *board;
    sh_int dam;

    if ( !argument )
    {
        bug( "do_examine: null argument." );
	    return;
    }

    if ( !ch )
    {
        bug( "do_examine: null ch." );
	    return;
    }

    one_argument( argument, arg );

    if ( arg.empty() )
    {
	send_to_char( "Examine what?\n", ch );
	return;
    }

    do_look_str( ch, str_printf("%s noprog", arg.c_str() ) );

    /*
     * Support for looking at boards, checking equipment conditions,
     * and support for trigger positions by Thoric
     */
    if ( ( obj = get_obj_here( ch, arg ) ) != NULL )
    {
	if ( (board = get_board( obj )) != NULL )
	{
	   if ( board->num_posts )
	     ch_printf( ch, "There are about %d notes posted here.  Type 'note list' to list them.\n", board->num_posts );
	   else
	     send_to_char( "There aren't any notes posted here.\n", ch );
	}

	switch ( obj->item_type )
	{
	default:
	    break;

	case ITEM_ARMOR:
	    if ( obj->value[1] == 0 )
	      obj->value[1] = obj->value[0];
	    if ( obj->value[1] == 0 )
	      obj->value[1] = 1;
	    dam = (sh_int) ((obj->value[0] * 10) / obj->value[1]);
	    buf = "As you look more closely, you notice that it is ";
	    if (dam >= 10) buf += "in superb condition.";
            else if (dam ==  9) buf += "in very good condition.";
            else if (dam ==  8) buf += "in good shape.";
            else if (dam ==  7) buf += "showing a bit of wear.";
            else if (dam ==  6) buf += "a little run down.";
            else if (dam ==  5) buf += "in need of repair.";
            else if (dam ==  4) buf += "in great need of repair.";
            else if (dam ==  3) buf += "in dire need of repair.";
            else if (dam ==  2) buf += "very badly worn.";
            else if (dam ==  1) buf += "practically worthless.";
            else if (dam <=  0) buf += "broken.";
                buf += "\n";
       send_to_char( buf, ch );
       break;

	case ITEM_WEAPON:
	    dam = INIT_WEAPON_CONDITION - obj->value[0];
	    buf = "As you look more closely, you notice that it is ";
	    if (dam ==  0) buf += "in superb condition.";
            else if (dam ==  1) buf += "in excellent condition.";
            else if (dam ==  2) buf += "in very good condition.";
            else if (dam ==  3) buf += "in good shape.";
            else if (dam ==  4) buf += "showing a bit of wear.";
            else if (dam ==  5) buf += "a little run down.";
            else if (dam ==  6) buf += "in need of repair.";
            else if (dam ==  7) buf += "in great need of repair.";
            else if (dam ==  8) buf += "in dire need of repair.";
            else if (dam ==  9) buf += "very badly worn.";
            else if (dam == 10) buf += "practically worthless.";
            else if (dam == 11) buf += "almost broken.";
            else if (dam == 12) buf += "broken.";
    	    buf += "\n";

        send_to_char( buf, ch );
        if (BV_IS_SET(obj->objflags, WEAPON_BLASTER) || BV_IS_SET(obj->objflags,WEAPON_BOWCASTER))
//	    if (obj->value[3] == WEAPON_BLASTER )
	    {
		  if (obj->blaster_setting == BLASTER_FULL)
	    		ch_printf( ch, "It is set on FULL power.\n");
	  	  else if (obj->blaster_setting == BLASTER_HIGH)
	    		ch_printf( ch, "It is set on HIGH power.\n");
	  	  else if (obj->blaster_setting == BLASTER_NORMAL)
	    		ch_printf( ch, "It is set on NORMAL power.\n");
	  	  else if (obj->blaster_setting == BLASTER_HALF)
	    		ch_printf( ch, "It is set on HALF power.\n");
	  	  else if (obj->blaster_setting == BLASTER_LOW)
	    		ch_printf( ch, "It is set on LOW power.\n");
	  	  else if (obj->blaster_setting == BLASTER_STUN)
	    		ch_printf( ch, "It is set on STUN.\n");
	  	  ch_printf( ch, "It has from %d to %d shots remaining.\n", obj->value[4]/5 , obj->value[4] );
	    }
        else if ( (BV_IS_SET(obj->objflags,WEAPON_LIGHTSABER)) || (BV_IS_SET(obj->objflags,WEAPON_VIBRO_BLADE)) 
                || (BV_IS_SET(obj->objflags,WEAPON_FORCE_PIKE)) || (BV_IS_SET(obj->objflags,WEAPON_VIBRO_AXE)))
	    {
		   ch_printf( ch, "It has %d/%d units of charge remaining.\n", obj->value[4] , obj->value[5] );
	    }        
	    break;

	case ITEM_FOOD:
	    if ( obj->timer > 0 && obj->value[1] > 0 )
	      dam = (obj->timer * 10) / obj->value[1];
	    else
	      dam = 10;
	    buf = "As you examine it carefully you notice that it ";
	    if (dam >= 10) buf += "is fresh.";
            else if (dam ==  9) buf += "is nearly fresh.";
            else if (dam ==  8) buf += "is perfectly fine.";
            else if (dam ==  7) buf += "looks good.";
            else if (dam ==  6) buf += "looks ok.";
            else if (dam ==  5) buf += "is a little stale.";
            else if (dam ==  4) buf += "is a bit stale.";
            else if (dam ==  3) buf += "smells slightly off.";
            else if (dam ==  2) buf += "smells quite rank.";
            else if (dam ==  1) buf += "smells revolting.";
            else if (dam <=  0) buf += "is crawling with maggots.";
    	    buf += "\n";
	    send_to_char( buf, ch );
	    break;

	case ITEM_SWITCH:
	case ITEM_LEVER:
	case ITEM_PULLCHAIN:
	    if ( IS_SET( obj->value[0], TRIG_UP ) )
		send_to_char( "You notice that it is in the up position.\n", ch );
	    else
		send_to_char( "You notice that it is in the down position.\n", ch );
	    break;
	case ITEM_BUTTON:
	    if ( IS_SET( obj->value[0], TRIG_UP ) )
		send_to_char( "You notice that it is depressed.\n", ch );
	    else
		send_to_char( "You notice that it is not depressed.\n", ch );
	    break;

        case ITEM_CORPSE_PC:
	case ITEM_CORPSE_NPC:
            {
		sh_int timerfrac = obj->timer;
		if ( obj->item_type == ITEM_CORPSE_PC )
		timerfrac = (int)obj->timer / 8 + 1; 

		switch (timerfrac)
		{
		    default:
			send_to_char( "This corpse has recently been slain.\n", ch );
			break;
		    case 4:
			send_to_char( "This corpse was slain a little while ago.\n", ch );
			break;
		    case 3:
			send_to_char( "A foul smell rises from the corpse, and it is covered in flies.\n", ch );
			break;
		    case 2:
			send_to_char( "A writhing mass of maggots and decay, you can barely go near this corpse.\n", ch );
			break;
		    case 1:
		    case 0:
			send_to_char( "Little more than bones, there isn't much left of this corpse.\n", ch );
			break;
		}
            }
	    if ( IS_OBJ_STAT( obj, ITEM_COVERING ) )
	      break;
	    send_to_char( "When you look inside, you see:\n", ch );
	    do_look_str( ch, str_printf("in %s noprog", arg.c_str() ) );
	    break;
	
	case ITEM_DROID_CORPSE:
            {
		sh_int timerfrac = obj->timer;
		
		switch (timerfrac)
		{
		    default:
			send_to_char( "These remains are still smoking.\n", ch );
			break;
		    case 4:
			send_to_char( "The parts of this droid have cooled down completely.\n", ch );
			break;
		    case 3:
			send_to_char( "The broken droid components are beginning to rust.\n", ch );
			break;
		    case 2:
			send_to_char( "The pieces are completely covered in rust.\n", ch );
			break;
		    case 1:
		    case 0:
			send_to_char( "All that remains of it is a pile of crumbling rust.\n", ch );
			break;
		}
            }
		
	    break;

	case ITEM_CONTAINER:
	    if ( IS_OBJ_STAT( obj, ITEM_COVERING ) )
	      break;
	    [[fallthrough]];
	case ITEM_DRINK_CON:
	    send_to_char( "When you look inside, you see:\n", ch );
	    do_look_str( ch, str_printf("in %s noprog", arg.c_str() ) );
	}
	if ( IS_OBJ_STAT( obj, ITEM_COVERING ) )
	{
	    do_look_str( ch, str_printf("in %s noprog", arg.c_str() ) );
	}
	oprog_examine_trigger( ch, obj );
	if( char_died(ch) || obj_extracted(obj) )
	  return;

	check_for_trap( ch, obj, TRAP_EXAMINE );
    }
    return;
}


void do_exits( CHAR_DATA *ch, char *argument )
{
    std::string buf;
    EXIT_DATA *pexit;
    bool found;
    bool fAuto;

    if ( !ch || !ch->in_room )
        return;

    set_char_color( AT_EXITS, ch );
    buf.clear();
    fAuto  = argument && !str_cmp( argument, "auto" );

    if ( !check_blind( ch ) )
	    return;
    if( !IS_NPC( ch )
        && !BV_IS_SET( ch->act, PLR_HOLYLIGHT )
        && !IS_AFFECTED( ch, AFF_TRUESIGHT ) && !IS_AFFECTED( ch, AFF_INFRARED ) && room_is_dark( ch->in_room ) )
    {
        set_char_color( AT_DGREY, ch );
        send_to_char( "It is pitch black ... \r\n", ch );
        return;
    }
    buf = fAuto ? "Exits:" : "Obvious exits:\n";

    found = FALSE;
    for ( pexit = ch->in_room->first_exit; pexit; pexit = pexit->next )
    {
	if ( pexit->to_room
	&&  !BV_IS_SET(pexit->exit_info, EXFLAG_HIDDEN) )
	{
	    const char *dir_str = (pexit->vdir >= 0 && pexit->vdir <= MAX_DIR + 1)
	        ? dir_name[pexit->vdir] : "none";
	    const char *room_name = pexit->to_room->name ? pexit->to_room->name : "";
	    found = TRUE;
	    if ( !fAuto )
	    {	
            if ( BV_IS_SET(pexit->exit_info, EXFLAG_CLOSED) )
            {
                buf += str_printf("%-5s - (closed)\n",
                capitalize( dir_str ).c_str() );
            }
            else if ( BV_IS_SET(pexit->exit_info, EXFLAG_WINDOW) )
            {
                buf += str_printf("%-5s - (window)\n",
                capitalize( dir_str ).c_str() );
            }
            else if ( BV_IS_SET(pexit->exit_info, EXFLAG_xAUTO) )
            {
                const char *kw = (pexit->keyword && pexit->keyword[0] != '\0')
                    ? pexit->keyword : dir_str;
                buf += str_printf("%-5s - %s\n",
                    capitalize( kw ).c_str(),
                    room_is_dark( pexit->to_room )
                    ?  "Too dark to tell"
                    : room_name );
            }
            else
                buf += str_printf("%-5s - %s\n",
                capitalize( dir_str ).c_str(),
                room_is_dark( pexit->to_room )
                ?  "Too dark to tell"
                : room_name );
	    }
	    else
	    {
	        buf += str_printf(" %s",
		    capitalize( dir_str ).c_str() );
	    }
	}
    }

    if ( !found )
	buf += fAuto ? " none.\n" : "None.\n";
    else
      if ( fAuto )
	buf += ".\n";
    send_to_char( buf, ch );
    return;
}

char *	const	day_name	[] =
{
    "Palpatine", "Contraversy", "Protest", "Order", "Destruction",
    "Rebellion", "Strife"
};

char *	const	month_name	[] =
{
    "Winter", "The Rise of the Old Republic", "Peace", "Naboo's Struggle",
    "The Senator's Election", "the Spring", "The Rise of the New Order", "Trust", "Betrayal",
    "the Summer", "the Heat", "The Senate's Final Dismissal", "The Dark Side", "Alderaan's Punishment",
    "The Fall of the Machine", "The Search for Rebellion", "The Rise of a Jedi"
};

void do_time( CHAR_DATA *ch, char *argument )
{
    (void)argument;
    extern char str_boot_time[];
    extern char reboot_time[];
    std::string suf;
    int day;

    day     = time_info.day + 1;

	 if ( day > 4 && day <  20 ) suf = "th";
    else if ( day % 10 ==  1       ) suf = "st";
    else if ( day % 10 ==  2       ) suf = "nd";
    else if ( day % 10 ==  3       ) suf = "rd";
    else                             suf = "th";

    set_char_color( AT_YELLOW, ch );
    ch_printf( ch,
	"It is %d o'clock %s, Day of %s, %d%s the Month of %s.\n"  
        "The mud started up at:    %s\r"
        "The system time (E.S.T.): %s\r"
        "Next Reboot is set for:   %s\r",

	(time_info.hour % 12 == 0) ? 12 : time_info.hour % 12,
	time_info.hour >= 12 ? "pm" : "am",
	day_name[day % 7],
	day, suf.c_str(),
	month_name[time_info.month],
	str_boot_time,
	(char *) ctime( &current_time ),
	reboot_time
	);

    return;
}



void do_weather( CHAR_DATA *ch, char *argument )
{
    (void)argument;
    static char * const sky_look[4] =
    {
	"cloudless",
	"cloudy",
	"rainy",
	"lit by flashes of lightning"
    };

    if ( !IS_OUTSIDE(ch) )
    {
	send_to_char( "You can't see the sky from here.\n", ch );
	return;
    }

    set_char_color( AT_BLUE, ch );
    ch_printf( ch, "The sky is %s and %s.\n",
	sky_look[weather_info.sky],
	weather_info.change >= 0
	? "a warm southerly breeze blows"
	: "a cold northern gust blows"
	);
    return;
}


/*
 * Moved into a separate function so it can be used for other things
 * ie: online help editing				-Thoric
 */
HELP_DATA *get_help(CHAR_DATA *ch, const std::string& argument_in)
{
    std::string argument = argument_in;
    std::string argall;
    std::string argone;
    std::string argnew;
    HELP_DATA *pHelp;
    int lev;

    if (argument.empty())
        argument = "summary";

    if (isdigit(static_cast<unsigned char>(argument[0])))
    {
        lev = number_argument(argument, argnew);
        argument = argnew;
    }
    else
        lev = -2;

    /*
     * Tricky argument handling so 'help a b' doesn't match a.
     */
    while (!argument.empty())
    {
        argument = one_argument(argument, argone);
        if (!argall.empty())
            argall += ' ';
        argall += argone;
    }

    if (argall.empty() && argument_in == "'")
        argall = "'";

    for (pHelp = resolve_game_context(ch->game)->first_help; pHelp; pHelp = pHelp->next)
    {
        if (pHelp->level > get_trust(ch))
            continue;
        if (lev != -2 && pHelp->level != lev)
            continue;

        if (is_name(argall, pHelp->keyword))
            return pHelp;
    }

    return NULL;
}

// Ranks by number of matches between two whole words.
// Coded for the Similar Helpfiles Snippet by Senir.
sh_int str_similarity( const std::string &astr, const std::string &bstr )
{
    sh_int matches = 0;
    size_t len = std::min( astr.size(), bstr.size() );

    for ( size_t i = 0; i < len; ++i )
    {
        if ( LOWER( astr[i] ) == LOWER( bstr[i] ) )
            matches++;
    }

    return matches;
}

// Ranks by number of matches until there's a nonmatching character between two words.
// Coded for the Similar Helpfiles Snippet by Senir.
sh_int str_prefix_level( const std::string &astr, const std::string &bstr )
{
    sh_int matches = 0;
    size_t len = std::min( astr.size(), bstr.size() );

    for ( size_t i = 0; i < len; ++i )
    {
        if ( LOWER( astr[i] ) == LOWER( bstr[i] ) )
            matches++;
        else
            return matches;
    }

    return matches;
}

// Main function of Similar Helpfiles Snippet by Senir. It loops through all of the
// helpfiles, using the string matching function defined to find the closest matching
// helpfiles to the argument. It then checks for singles. Then, if matching helpfiles
// are found at all, it loops through and prints out the closest matching helpfiles.
// If its a single(there's only one), it opens the helpfile.
void similar_help_files(CHAR_DATA *ch, const std::string& argument)
{
    HELP_DATA *pHelp = NULL;
    std::string word;
    sh_int lvl = 0;
    bool single = FALSE;

    send_to_pager("&C&BSimilar Help Files:\n", ch);

    /* First pass: find best similarity level */
    for (pHelp = resolve_game_context(ch->game)->first_help; pHelp; pHelp = pHelp->next)
    {
        if (pHelp->level > get_trust(ch))
            continue;

        std::string extension = pHelp->keyword;

        while (!extension.empty())
        {
            extension = one_argument(extension, word);

            int sim = str_similarity(argument, word);

            if (sim > lvl)
            {
                lvl = sim;
                single = TRUE;
            }
            else if (sim == lvl && lvl > 0)
            {
                single = FALSE;
            }
        }
    }

    if (lvl == 0)
    {
        send_to_pager("&C&GNo similar help files.\n", ch);
        return;
    }

    /* Second pass: display matches or open best match */
    for (pHelp = resolve_game_context(ch->game)->first_help; pHelp; pHelp = pHelp->next)
    {
        if (pHelp->level > get_trust(ch))
            continue;

        std::string extension = pHelp->keyword;

        while (!extension.empty())
        {
            extension = one_argument(extension, word);

            if (str_similarity(argument, word) >= lvl)
            {
                if (single)
                {
                    send_to_pager("&C&GOpening closest helpfile.&C\n", ch);

                    if (pHelp->level >= 0 && str_cmp(argument, "imotd"))
                    {
                        send_to_pager(pHelp->keyword, ch);
                        send_to_pager("\n", ch);
                    }

                    if (pHelp->text[0] == '.')
                        send_to_pager(pHelp->text + 1, ch);
                    else
                        send_to_pager(pHelp->text, ch);

                    return;
                }

                pager_printf(ch, "&C&G   %s\n", pHelp->keyword);
                break;
            }
        }
    }
}


/*
 * Now this is cleaner
 */
void do_help( CHAR_DATA *ch, char *argument )
{
    HELP_DATA *pHelp;

    if ( !argument || argument[0] == '\0')
    {
      argument = "help";
      //return;
    }

    if ( (pHelp = get_help( ch, argument )) == NULL )
    {
	//  Looks better printing out the missed argument before going to similar
        //  helpfiles. - Senir
        pager_printf( ch, "&C&wNo help on \'%s\' found.\n", argument );

//      append_file( ch, HELP_FILE, nohelp );  // Records attempted helpfile

        similar_help_files(ch, argument);
	    return;
    }

    if ( pHelp->level >= 0 && str_cmp( argument, "imotd" ) )
    {
    	send_to_pager( pHelp->keyword, ch );
	    send_to_pager( "\n", ch );
    }

    if ( !IS_NPC(ch) && BV_IS_SET( ch->act , PLR_SOUND ) )
        send_to_pager( "!!SOUND(help)", ch );

    /*
     * Strip leading '.' to allow initial blanks.
     */
    if ( pHelp->text[0] == '.' )
	send_to_pager( pHelp->text+1, ch );
    else
	send_to_pager( pHelp->text  , ch );

/*    if( pHelp->timemoded )
    {
      send_to_pager( asctime("Last Modified: ", ch );
      send_to_pager( asctime(pHelp->timemoded, ch );
      send_to_pager( "\n", ch );
    }
*/
    return;
}

/*
 * Help editor							-Thoric
 */
void do_hedit( CHAR_DATA *ch, char *argument )
{
    HELP_DATA *pHelp;

    if ( !ch->desc || ch->desc->closing || ch->desc->write_failed )
    {
	send_to_char( "You have no descriptor.\n", ch );
	return;
    }

    CHECK_SUBRESTRICTED( ch );

    switch( ch->substate )
    {
	default:
	  break;
	case SUB_HELP_EDIT:
	  if ( (pHelp = (HELP_DATA *) ch->dest_buf) == NULL )
	  {
	    bug( "%s: sub_help_edit: NULL ch->dest_buf", __func__ );
		stop_editing( ch );
		return;
	  }
	  STR_DISPOSE( pHelp->text );
      char *chbuf = copy_buffer( ch );
	  pHelp->text = str_dup(chbuf);
      STRFREE( chbuf );
	  stop_editing( ch );
	  return;
    }
    if ( ch->substate != SUB_HELP_EDIT && (!argument || argument[0] == '\0') )
    {
	send_to_char( "Syntax: hedit <keyword>\n", ch );
	return;
    }
    if ( (pHelp = get_help( ch, argument )) == NULL )	/* new help */
    {
    //	char argnew[MAX_INPUT_LENGTH];
        int lev;

    /*	if ( isdigit(argument[0]) )
        {
            lev = number_argument( argument, argnew );
            argument = argnew;
        } 	else
    */	lev = get_trust(ch);
        CREATE( pHelp, HELP_DATA, 1 );
        pHelp->game = ch->game;
        pHelp->keyword = str_dup( strupper(argument) );
        pHelp->text    = str_dup( "" );
        pHelp->level   = lev;
        add_help( pHelp );
    }
    ch->substate = SUB_HELP_EDIT;
    ch->dest_buf = pHelp;
    start_editing( ch, pHelp->text );
}

/*
 * Stupid leading space muncher fix				-Thoric
 */
char *help_fix( char *text )
{
    char *fixed;

    if ( !text )
      return "";
    fixed = strip_cr(text);
    if ( fixed[0] == ' ' )
      fixed[0] = '.';
    return fixed;
}

void do_hset( CHAR_DATA *ch, char *argument )
{
    HELP_DATA *pHelp;
    std::string arg1;
    std::string arg2;
    std::string argumentstr = argument;


    smash_tilde( argumentstr );
    argumentstr = one_argument( argumentstr, arg1 );
    if ( arg1.empty() )
    {
        send_to_char( "Syntax: hset <field> [value] [help page]\n",	ch );
        send_to_char( "\n",						ch );
        send_to_char( "Field being one of:\n",			ch );
        send_to_char( "  level keyword remove save\n",		ch );
        return;
    }

    if ( !str_cmp( arg1, "save" ) )
    {
        FILE *fpout;

        log_string_plus( "Saving help.are...", LOG_NORMAL, LEVEL_GREATER );

        rename( "help.are", "help.are.bak" );
        FCLOSE( fpReserve );
        if ( ( fpout = fopen( "help.are", "w" ) ) == NULL )
        {
        bug( "hset save: fopen" );
        perror( "help.are" );
        fpReserve = fopen( NULL_FILE, "r" );
        return;
        }
        
        fprintf( fpout, "#AREA   Help Index~\n\n#HELPS\n\n" );
        for ( pHelp = resolve_game_context(ch->game)->first_help; pHelp; pHelp = pHelp->next )
            fprintf( fpout, "%d %s~\n%s~\n\n",
                pHelp->level, pHelp->keyword, help_fix(pHelp->text) );

        fprintf( fpout, "0 $~\n\n\n#$\n" );
        FCLOSE( fpout );
        fpReserve = fopen( NULL_FILE, "r" );
        send_to_char( "Saved.\n", ch );
        return;
    }
    if ( str_cmp( arg1, "remove" ) )
	    argumentstr = one_argument( argumentstr, arg2 );

    if ( (pHelp = get_help( ch, argumentstr )) == NULL )
    {
        send_to_char( "Cannot find help on that subject.\n", ch );
        return;
    }
    if ( !str_cmp( arg1, "remove" ) )
    { 	
        GameContext *ctx = resolve_game_context(ch->game);
        olc_invalidate_target( pHelp, "The help entry you were editing was removed; editing aborted.\n" );
        for ( CHAR_DATA *ech = ctx->first_char; ech; ech = ech->next )
        {
            if ( ech->dest_buf == pHelp &&
                 ( ech->substate == SUB_HELP_EDIT ||
                   ( ech->substate == SUB_RESTRICTED && ech->desc && ech->desc->connected == CON_EDITING ) ) )
            {
                stop_editing( ech );
                ech->substate = SUB_NONE;
                ech->dest_buf = NULL;
                ech->spare_ptr = NULL;
                ech->last_cmd = NULL;
                if ( ech->desc && ech->desc->connected == CON_EDITING )
                    ech->desc->connected = CON_PLAYING;
                if ( ech->desc && !ech->desc->closing && !ech->desc->write_failed && ech->desc->descriptor >= 0 )
                    send_to_char( "The help entry you were editing was removed; editing aborted.\n", ech );
            }
        }
        UNLINK( pHelp, ctx->first_help, ctx->last_help, next, prev );
        STR_DISPOSE( pHelp->text );
        STR_DISPOSE( pHelp->keyword );
        DISPOSE( pHelp );
        send_to_char( "Removed.\n", ch );
        return;
    }
    if( !str_cmp( arg1, "level" ) )
    {
        int lev;

        if( !is_number(arg2) )
        {
            send_to_char( "Level field must be numeric.\r\n", ch );
            return;
        }

        lev = strtoi(arg2);
        if( lev < -1 || lev > get_trust(ch) )
        {
            send_to_char( "You can't set the level to that.\r\n", ch );
            return;
        }
        pHelp->level = lev;
        send_to_char( "Done.\r\n", ch );
        return;
    }
    if ( !str_cmp( arg1, "keyword" ) )
    {
        STR_DISPOSE( pHelp->keyword );
        pHelp->keyword = str_dup( strupper(arg2) );
        send_to_char( "Done.\n", ch );
        return;
    }

    do_hset( ch, "" );
}

/*
 * Show help topics in a level range				-Thoric
 * Idea suggested by Gorog
 */
void do_hlist( CHAR_DATA *ch, char *argument )
{
    int min, max, minlimit, maxlimit, cnt;
    std::string arg;
    std::string argumentstr;
    HELP_DATA *help;

    maxlimit = get_trust(ch);
    minlimit = maxlimit >= LEVEL_GREATER ? -1 : 0;
    argumentstr = one_argument( argument, arg );
    if ( !arg.empty() )
    {
	min = URANGE( minlimit, strtoi(arg), maxlimit );
	if ( !argumentstr.empty() )
	    max = URANGE( min, strtoi(argumentstr), maxlimit );
	else
	    max = maxlimit;
    }
    else
    {
	min = minlimit;
	max = maxlimit;
    }
    set_pager_color( AT_GREEN, ch );
    pager_printf( ch, "Help Topics in level range %d to %d:\n\n", min, max );
    for ( cnt = 0, help = resolve_game_context(ch->game)->first_help; help; help = help->next )
	if ( help->level >= min && help->level <= max )
	{
	    pager_printf( ch, "  %3d %s\n", help->level, help->keyword );
	    ++cnt;
	}
    if ( cnt )
	pager_printf( ch, "\n%d pages found.\n", cnt );
    else
	send_to_char( "None found.\n", ch );
}


/* 
 * New do_who with WHO REQUEST, clan, race and homepage support.  -Thoric
 *
 * Latest version of do_who eliminates redundant code by using linked lists.
 * Shows imms separately, indicates guest and retired immortals.
 * Narn, Oct/96

 * Changed it so that only immortals can access the who clan list for
 * a clan other than your own, as well as who level information.

 * *wanted for murder* flags will no only show up for immortals

 * Darrik Vequir, Feb/00

 * Who will now show forcers for immortals - DV Sep/00

 * Races will no longer show up for mortals - DV Oct/00

 */
void do_who( CHAR_DATA *ch, char *argument )
{
  std::string buf;
  std::string clan_name;
  std::string invis_str;
  std::string char_name;
  std::string extra_title;
  std::string race_text;
  DESCRIPTOR_DATA *d;
  int iRace;
  int iLevelLower;
  int iLevelUpper;
  int nNumber;
  int nMatch;
  int whocloakcount = 0;
  bool rgfRace[MAX_RACE];
  bool fRaceRestrict;
  bool fImmortalOnly;
  bool fShowHomepage;
  bool fClanMatch; /* SB who clan */
  bool NullCh = FALSE;
  CLAN_DATA *pClan;
  FILE *whoout;
//PC_DATA *pcdata;

    /*
    #define WT_IMM    0;
    #define WT_MORTAL 1;
    */

  WHO_DATA *cur_who = NULL;
  WHO_DATA *next_who = NULL;
  WHO_DATA *first_mortal = NULL;
  WHO_DATA *first_newbie = NULL;
  WHO_DATA *first_imm = NULL;

  if ( !ch )
    return;

  struct WhoNullChGuard
  {
    CHAR_DATA *ch_ptr = nullptr;
    PC_DATA *orig_pcdata = nullptr;
    sh_int orig_top_level = 0;
    sh_int orig_trust = 0;
    ROOM_INDEX_DATA *orig_in_room = nullptr;
    bool active = false;

    WhoNullChGuard(CHAR_DATA *c)
    {
      if ( c && !c->pcdata )
      {
        active = true;
        ch_ptr = c;
        orig_pcdata = c->pcdata;
        orig_top_level = c->top_level;
        orig_trust = c->trust;
        orig_in_room = c->in_room;
        c->top_level = 1;
        c->trust = 0;
        c->pcdata = new PC_DATA();
        c->in_room = get_room_index( ROOM_VNUM_LIMBO );
      }
    }
    ~WhoNullChGuard()
    {
      if ( active && ch_ptr )
      {
        delete ch_ptr->pcdata;
        ch_ptr->pcdata = orig_pcdata;
        ch_ptr->top_level = orig_top_level;
        ch_ptr->trust = orig_trust;
        ch_ptr->in_room = orig_in_room;
      }
    }
  };

  /*
   * Set default arguments.
   */ 
  iLevelLower    = 0;
  iLevelUpper    = MAX_LEVEL;

  fRaceRestrict  = FALSE;
  fImmortalOnly  = FALSE;
#ifdef MCCP
  bool fCompressOnly;
  fCompressOnly  = FALSE;
#endif
  fShowHomepage  = FALSE;
  fClanMatch	   = FALSE; /* SB who clan  */
  whoout         = NULL;

  for ( iRace = 0; iRace < MAX_RACE; iRace++ )
    rgfRace[iRace] = FALSE;

  NullCh = ( !ch->pcdata ) ? TRUE : FALSE;
  WhoNullChGuard null_ch_guard( ch );
  /*
   * Parse arguments.
   */

  std::string argstr = argument ? argument : "";   
  nNumber = 0;
  for ( ;; )
  {
    std::string arg;

    argstr = one_argument( argstr, arg );
    if ( arg.empty() )
      break;

	 if ( is_number( arg ) )
    {
      if (ch->top_level >= LEVEL_IMMORTAL)
      {
        switch ( ++nNumber )
        {
          case 1: iLevelLower = strtoi( arg ); break;
          case 2: iLevelUpper = strtoi( arg ); break;
          default:
            send_to_char( "Only two level numbers allowed.\n", ch );             return;
        }
      }
      else
      {
        send_to_char( "This can only be used by immortals.\n", ch );
      	 return;
      }
    }
    else
    {
    /* activate/deactivate whoCloak Darrik Vequir */
      if ( !str_cmp( arg, "on" ) && ch->pcdata )
      {
        if (!ch->pcdata->whoCloak)
        {
          send_to_char( "Who Cloaking is on.\n", ch );
          ch->pcdata->whoCloak = TRUE;
          return;
        }
        else
        {
          send_to_char( "Who Cloaking is already on.\n", ch);
          return;
        }
      }
	   if ( !str_cmp( arg, "off" ) && ch->pcdata )
      {
        if (ch->pcdata->whoCloak)
        { send_to_char( "Who Cloaking is off.\n", ch );
          ch->pcdata->whoCloak = FALSE;
          return;
        }
        else
        {
          send_to_char( "Who Cloaking is already off.\n", ch);
          return;
        }
      }

	   if ( arg.length() < 3 )
      {
        send_to_char( "Be a little more specific please.\n", ch );
        return;
      }

	  /*
      * Look for classes to turn on.
      */

      if ( !str_cmp( arg, "imm" ) || !str_cmp( arg, "gods" ) )
        fImmortalOnly = TRUE;
#ifdef MCCP
        else if ( !str_cmp ( arg, "compress" ) )
          fCompressOnly = TRUE;
#endif
        else
        {
            if ( !str_cmp( arg, "www" ) )
                fShowHomepage = TRUE;
	        else		 /* SB who clan (order), guild */
            {
                if (!str_cmp( arg, "clan" ) && ch->pcdata && ch->pcdata->clan && ch->pcdata->clan->name)
                    arg = ch->pcdata->clan->name;
                if ( (pClan = get_clan (arg)) && (fClanMatch != TRUE))
                {
                    if ((ch->top_level >= LEVEL_IMMORTAL) || (ch->pcdata && ch->pcdata->clan && ch->pcdata->clan->name && pClan->name && !strcmp(ch->pcdata->clan->name, pClan->name)))
                    {
                    fClanMatch = TRUE;
                    }
                    else
                    {
                    send_to_char("&ROnly immortal's can do that to another clan!&w\r\n", ch);
                    return;
                    }
                }
                else
                {
                    for ( iRace = 0; iRace < MAX_RACE; iRace++ )
                    {
                    if ( IS_GOD(ch) && (!str_cmp( arg, race_table[iRace].race_name ) ) )
                    {
                        rgfRace[iRace] = TRUE;
                        break;
                    }
                    }
                    if ( iRace != MAX_RACE )
                    fRaceRestrict = TRUE;
                    if ( iRace == MAX_RACE && fClanMatch == FALSE )
                    {
                    send_to_char( "Only immortals can do that.\n", ch );
                    return;
                    }
                }
            }
      }
    }
  }
	 /*
	  * Now find matching chars.
	  */
	 nMatch = 0;
	 buf.clear();
	 if ( !NullCh )
	    set_pager_color( AT_GREEN, ch );
	 else
	 {
	if ( fShowHomepage )
	  whoout = fopen( WEBWHO_FILE, "w" );
	else
	  whoout = fopen( WHO_FILE, "w" );
	if ( !whoout )
	{
	  bug( "do_who: cannot open who output file" );
	  return;
	}
	 }

/* start from last to first to get it in the proper order */
	 for ( d = resolve_game_context(ch->game)->last_descriptor; d; d = d->prev )
	 {
	CHAR_DATA *wch;
	std::string race;
        char force_char = ' ';

	if ( (d->connected != CON_PLAYING && d->connected != CON_EDITING)
	|| !d->character
	|| ( !can_see( ch, d->character ) && IS_IMMORTAL( d->character ) )
	|| d->original)
		 continue;
	wch   = d->original ? d->original : d->character;
	if ( !wch || !wch->pcdata )
		 continue;
	if ( wch->top_level < iLevelLower
	||   wch->top_level > iLevelUpper
	|| ( fImmortalOnly  && wch->top_level < LEVEL_IMMORTAL )
#ifdef MCCP
	|| ( fCompressOnly && !d->out_compress )
#endif
	|| ( fRaceRestrict && (wch->race < 0 || wch->race >= MAX_RACE || !rgfRace[wch->race]) )
	|| ( fClanMatch && ( pClan != wch->pcdata->clan ))  /* SB */ )
		 continue;
	nMatch++;
   /* added optional invisibility on the who list to players who want it.
      Darrik Vequir */

   if ( (wch->pcdata->whoCloak == TRUE) && (ch->top_level < LEVEL_GREATER)) // Changed WC check for Greater, which was 107+ at this time. DV 5-3-04
   {
       whocloakcount++;
       continue;
   }

	const bool has_title = ( wch->pcdata->title && wch->pcdata->title[0] != '\0' );
	if ( fShowHomepage
	&&   wch->pcdata->homepage
	&&   wch->pcdata->homepage[0] != '\0' )
	  char_name = str_printf( "<A HREF=\"%s\">%s</A>",
		show_tilde( wch->pcdata->homepage ), wch->name ? wch->name : "" );
	else if ( !has_title )
	  char_name = wch->name ? wch->name : "";
	else
	  char_name = "";

	if ( IS_GOD(ch) )
	{
	  const char *rname = (wch->race >= 0 && wch->race < MAX_RACE)
		? race_table[wch->race].race_name
		: get_flag_name(npc_race, wch->race, MAX_NPC_RACE);
	  race_text = str_printf( "(%s) ", rname ? rname : "Unknown" );
	}
	else
	  race_text = "";
	  
	race = race_text;

        if (wch->perm_frc > 0 && (ch->top_level >= LEVEL_GREATER) && !IS_IMMORTAL(wch))
        {
          if(wch->skill_level[FORCE_ABILITY] > 1)
            force_char = '*';
          else
            force_char = '+';
        }    

	switch ( wch->top_level )
	{
	default: break;
	case 200: race = "The Ghost in the Machine";	break;
	case MAX_LEVEL -  0: race = "Implementor";	break;
	case MAX_LEVEL -  1: race = "Head Administrator";	break;
	case MAX_LEVEL -  2: race = "Administrator";	break;
	case MAX_LEVEL -  3: race = "Builder";	break;
	case MAX_LEVEL -  4: race = "Builder";	break;
	}

        const bool is_disguised = !IS_IMMORTAL(wch)
            && ( wch->pcdata->learned[gsn_disguise] > 0 || wch->pcdata->learned[gsn_cloak] > 0 );
        if ( has_title && wch->name && !nifty_is_name(wch->name, wch->pcdata->title)
             && ( !is_disguised || ch->top_level > wch->top_level ) )
          extra_title = str_printf( " [%s]", wch->name );
        else
          extra_title = "";
        
        if ( IS_RETIRED( wch ) )
          race = "Retired";
        else if ( IS_GUEST( wch ) )
          race = "Guest";
	else if ( wch->pcdata->rank && wch->pcdata->rank[0] != '\0' )
	  race = wch->pcdata->rank;

	if ( wch->pcdata->clan && ( (!IS_NPC(ch) &&  ch->pcdata->clan
	&& ch->pcdata->clan == wch->pcdata->clan )
	|| IS_GOD( ch ) ) )
	{
          CLAN_DATA *pclan = wch->pcdata->clan;

	  clan_name = " (" ;

	    if ( wch->name && pclan->leader && !str_cmp( wch->name, pclan->leader ) )
              clan_name += "Leader, ";
            if ( wch->name && pclan->number1 && !str_cmp( wch->name, pclan->number1 ) )
              clan_name += "First, ";
            if ( wch->name && pclan->number2 && !str_cmp( wch->name, pclan->number2 ) )
              clan_name += "Second, ";

	  clan_name += pclan->name ? pclan->name : "(none)";
	  clan_name += ")";
	}
	else
	  clan_name = "";


	if ( BV_IS_SET(wch->act, PLR_WIZINVIS) )
	  invis_str = str_printf( "(%d) ", wch->pcdata->wizinvis );
	else
	  invis_str = "";

#define MAX_NAME    32
#define MAX_TITLE   64
#define MAX_EXTRA   32


/* Copy and truncate strings safely, handle NULL pointers */
if (char_name.length() > MAX_NAME)
    char_name = char_name.substr(0, MAX_NAME);

std::string safe_title;
safe_title = wch->pcdata->title ? wch->pcdata->title : "";
if (safe_title.length() > MAX_TITLE)
    safe_title = safe_title.substr(0, MAX_TITLE);

/* Format into buf safely */
buf = str_printf(
    "%c%s %s%s%s%s %s%s%s%s\n",
    force_char,
    race.c_str(),
    invis_str.c_str(),
    BV_IS_SET(wch->act, PLR_AFK) ? "[AFK] " : "",
    char_name.c_str(),
    safe_title.c_str(),
    extra_title.c_str(),
    wch->pcdata->whoCloak ? "<WC>" : "",
    clan_name.c_str(),
    BV_IS_SET(wch->act, PLR_KILLER) && (ch->top_level >= LEVEL_IMMORTAL)
        ? "&R [Wanted for Murder]&W"
        : "&W"
);


          /*
           * This is where the old code would display the found player to the ch.
           * What we do instead is put the found data into a linked list
           */

          /* First make the structure. */
          CREATE( cur_who, WHO_DATA, 1 );
          cur_who->text = str_dup( buf );
          if ( IS_IMMORTAL( wch ) )
            cur_who->type = WT_IMM;
          else if ( get_trust( wch ) <= 5 )
            cur_who->type = WT_NEWBIE;
          else
            cur_who->type = WT_MORTAL;
          
          /* Then put it into the appropriate list. */
          switch ( cur_who->type )
          {
            case WT_MORTAL:
              cur_who->next = first_mortal;
              first_mortal = cur_who;
              break;
            case WT_IMM:
              cur_who->next = first_imm;
              first_imm = cur_who;
              break;
            case WT_NEWBIE:
              cur_who->next = first_newbie;
              first_newbie = cur_who;
              break;
            
          }

    }


    /* Ok, now we have three separate linked lists and what remains is to 
     * display the information and clean up.
     */

     /* Deadly list removed for swr ... now only 2 lists */

    if ( first_newbie )
    {
      if ( NullCh )
        fprintf( whoout,"\n----------------------------------[ New Citizens ]----------------------------\n\n" );
      else
       send_to_pager( "\n&G----------------------------------[ New Citizens ]----------------------------&W\n\n", ch );
    }

    for ( cur_who = first_newbie; cur_who; cur_who = next_who )
    {
      if ( NullCh )
        fprintf( whoout, "%s", cur_who->text );
      else
        send_to_pager( cur_who->text, ch );
      next_who = cur_who->next;
      STR_DISPOSE( cur_who->text );
      DISPOSE( cur_who ); 
    } 


    if ( first_mortal )
    {
      if ( NullCh )
        fprintf( whoout,"\n--------------------------------[ Galactic Citizens ]-------------------------\n\n" );
      else
       send_to_pager( "\n&G--------------------------------[ Galactic Citizens ]-------------------------&W\n\n", ch );
    }

    for ( cur_who = first_mortal; cur_who; cur_who = next_who )
    {
      if ( NullCh )
        fprintf( whoout, "%s", cur_who->text );
      else
        send_to_pager( cur_who->text, ch );
      next_who = cur_who->next;
      STR_DISPOSE( cur_who->text );
      DISPOSE( cur_who ); 
    } 

    if ( first_imm )
    {
      if ( NullCh )
        fprintf( whoout, "\n-------------------------------[ Omnipresent Beings ]-------------------------\n\n" );
      else
       send_to_pager(  "\n&G-------------------------------[ Omnipresent Beings ]--------------------------&W\n\n", ch );
    }

    for ( cur_who = first_imm; cur_who; cur_who = next_who )
    {
      if ( NullCh )
        fprintf( whoout, "%s", cur_who->text );
      else
        send_to_pager( cur_who->text, ch );
      next_who = cur_who->next;
      STR_DISPOSE( cur_who->text );
      DISPOSE( cur_who ); 
    }

    if ( NullCh )
    {
        fprintf( whoout, "%d player%s.\n", nMatch, nMatch == 1 ? "" : "s" );
        FCLOSE( whoout );
        return;
    }

    set_char_color( AT_YELLOW, ch );
    if ( whocloakcount && ch->top_level <= 6 )
      ch_printf( ch, "%d player%s, %d who cloaked ( SEE HELP WHO CLOAK ).\n", nMatch, nMatch == 1 ? "" : "s", whocloakcount );
    else if ( whocloakcount )
      ch_printf( ch, "%d player%s, %d who cloaked.\n", nMatch, nMatch == 1 ? "" : "s", whocloakcount );
    else
      ch_printf( ch, "%d player%s.\n", nMatch, nMatch == 1 ? "" : "s" );

    return;
}


void do_compare( CHAR_DATA *ch, char *argument )
{
    std::string arg1;
    std::string arg2;
    std::string argumentstr;
    OBJ_DATA *obj1;
    OBJ_DATA *obj2;
    int value1;
    int value2;
    std::string msg;

    argumentstr = one_argument( argument, arg1 );
    argumentstr = one_argument( argumentstr, arg2 );
    if ( arg1.empty() )
    {
	send_to_char( "Compare what to what?\n", ch );
	return;
    }

    if ( ( obj1 = get_obj_carry( ch, arg1 ) ) == NULL )
    {
	send_to_char( "You do not have that item.\n", ch );
	return;
    }
     if ( arg2.empty() )
    {
	for ( obj2 = ch->first_carrying; obj2; obj2 = obj2->next_content )
	{
	    if ( obj2->wear_loc != WEAR_NONE
	    &&   can_see_obj( ch, obj2 )
	    &&   obj1->item_type == obj2->item_type
        &&  obj1->wear_flags.intersects_excluding(obj2->wear_flags, ITEM_TAKE) )
//	    && ( obj1->wear_flags & obj2->wear_flags & ~ITEM_TAKE) != 0 )
		break;
	}

	if ( !obj2 )
	{
	    send_to_char( "You aren't wearing anything comparable.\n", ch );
	    return;
	}
    }
    else
    {
	if ( ( obj2 = get_obj_carry( ch, arg2 ) ) == NULL )
	{
	    send_to_char( "You do not have that item.\n", ch );
	    return;
	}
    }

    value1	= 0;
    value2	= 0;

    if ( obj1 == obj2 )
    {
	msg = "You compare $p to itself.  It looks about the same.";
    }
    else if ( obj1->item_type != obj2->item_type )
    {
	msg = "You can't compare $p and $P.";
    }
    else
    {
	switch ( obj1->item_type )
	{
	default:
	    msg = "You can't compare $p and $P.";
	    break;

	case ITEM_ARMOR:
	    value1 = obj1->value[0];
	    value2 = obj2->value[0];
	    break;

	case ITEM_WEAPON:
	    value1 = obj1->value[1] + obj1->value[2];
	    value2 = obj2->value[1] + obj2->value[2];
	    break;
	}
    }

    if ( msg.empty() )
    {
	     if ( value1 == value2 ) msg = "$p and $P look about the same.";
	else if ( value1  > value2 ) msg = "$p looks better than $P.";
	else                         msg = "$p looks worse than $P.";
    }

    act( AT_PLAIN, msg.c_str(), ch, obj1, obj2, TO_CHAR );
    return;
}



void do_where( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    CHAR_DATA *victim;
    DESCRIPTOR_DATA *d;
    bool found;

    if (get_trust(ch) < LEVEL_IMMORTAL)
    {
       send_to_char( "If only life were really that simple...\n" , ch);
       return;
    }    

    one_argument( argument, arg );

    set_pager_color( AT_PERSON, ch );
    if ( arg.empty() )
    {
        if (get_trust(ch) >= LEVEL_IMMORTAL)
           send_to_pager( "Players logged in:\n", ch );
        else
           pager_printf( ch, "Players near you in %s:\n", ch->in_room->area->name );
	found = FALSE;
	{
	    std::vector<DESCRIPTOR_DATA *> targets;
	    for ( d = resolve_game_context(ch->game)->first_descriptor; d; d = d->next )
	    {
		if ( comm_desc_alive( d ) && (d->connected == CON_PLAYING || d->connected == CON_EDITING ) )
		    targets.push_back( d );
	    }
	    for ( DESCRIPTOR_DATA *td : targets )
	    {
		if ( char_died( ch ) )
		    return;
		if ( !comm_desc_alive( td ) || (td->connected != CON_PLAYING && td->connected != CON_EDITING ) )
		    continue;
		if ( ( victim = td->character ) != NULL
		&&   !IS_NPC(victim)
		&&   victim->in_room
		&&   (victim->in_room->area == ch->in_room->area || get_trust(ch) >= LEVEL_IMMORTAL )
		&&   can_see( ch, victim ) )
		{
		    found = TRUE;
		    pager_printf( ch, "%-28s %s\n",
			victim->name, victim->in_room->name );
		}
	    }
	}
	if ( !char_died( ch ) && !found )
	    send_to_char( "None\n", ch );
    }
    else
    {
	found = FALSE;
	for ( victim = resolve_game_context(ch->game)->first_char; victim; victim = victim->next )
	    if ( victim->in_room
	    &&   victim->in_room->area == ch->in_room->area
	    &&   !IS_AFFECTED(victim, AFF_HIDE)
	    &&   !IS_AFFECTED(victim, AFF_SNEAK)
	    &&   can_see( ch, victim )
	    &&   is_name( arg, victim->name ) )
	    {
		found = TRUE;
		pager_printf( ch, "%-28s %s\n",
		    safe_pers(victim, ch), victim->in_room->name );
		break;
	    }
	if ( !found )
	    act( AT_PLAIN, "You didn't find any $T.", ch, NULL, arg, TO_CHAR );
    }

    return;
}




void do_consider( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    CHAR_DATA *victim;
    std::string msg;
    int diff;

    one_argument( argument, arg );

    if ( arg.empty() )
    {
	send_to_char( "Consider killing whom?\n", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They're not here.\n", ch );
	return;
    }

    diff = ( victim->top_level - ch->top_level ) * 10 ;

    diff += (int) (victim->max_hit - ch->max_hit) / 10;

	 if ( diff <= -200) msg = "$N looks like a feather!";
    else if ( diff <= -150) msg = "Hey! Where'd $N go?";
    else if ( diff <= -100) msg = "Easy as picking off womp rats at beggers canyon!";
    else if ( diff <=  -50) msg = "$N is a wimp.";
    else if ( diff <=    0) msg = "$N looks weaker than you.";
    else if ( diff <=   50) msg = "$N looks about as strong as you.";
    else if ( diff <=  100) msg = "It would take a bit of luck...";
    else if ( diff <=  150) msg = "It would take a lot of luck, and a really big blaster!";
    else if ( diff <=  200) msg = "Why don't you just attack a star destoyer with a vibroblade?";
    else                    msg = "$N is built like an AT-AT!";
    act( AT_CONSIDER, msg, ch, NULL, victim, TO_CHAR );

    return;
}



/*
 * Place any skill types you don't want them to be able to practice
 * normally in this list.  Separate each with a space.
 * (Uses an is_name check). -- Altrag
 */
#define CANT_PRAC "Tongue"

void do_practice( CHAR_DATA *ch, char *argument )
{
    std::string buf;
    int sn;

    if ( IS_NPC(ch) )
	return;

    if ( argument[0] == '\0' )
    {
	int	col;
	sh_int	lasttype, cnt;

	GameContext *ctx = resolve_game_context(ch->game);
	col = cnt = 0;	lasttype = SKILL_SPELL;
	set_pager_color( AT_MAGIC, ch );
	for ( sn = 0; sn < ctx->top_sn; sn++ )
	{
	    if ( !ctx->skill_table[sn]->name )
		break;

            if ( ctx->skill_table[sn]->guild < 0 || ctx->skill_table[sn]->guild >= MAX_ABILITY )
                continue;

	    if ( strcmp(ctx->skill_table[sn]->name, "reserved") == 0
	    && ( IS_IMMORTAL(ch) ) )
	    {
		if ( col % 3 != 0 )
		    send_to_pager( "&r\n", ch );
	      send_to_pager(
"&R--------------------------------[Spells]---------------------------------\n&r", ch);
		col = 0;
	    }
	    if ( ctx->skill_table[sn]->type != lasttype )
	    {
		if ( !cnt )
		    send_to_pager( "&r                                (none)\n&w", ch );
		else
		if ( col % 3 != 0 )
		    send_to_pager( "\n&r", ch );
		pager_printf( ch,
"&R--------------------------------%ss---------------------------------\n&r",
			 get_flag_name(skill_tname, ctx->skill_table[sn]->type, SKILL_MAX));
		col = cnt = 0;
	    }
	    lasttype = ctx->skill_table[sn]->type;

            if ( ctx->skill_table[sn]->guild < 0 || ctx->skill_table[sn]->guild >= MAX_ABILITY )
                continue;

	    if (  ch->pcdata->learned[sn] <= 0  &&  ch->skill_level[ctx->skill_table[sn]->guild] < ctx->skill_table[sn]->min_level )
 	        continue;

	    if ( ch->pcdata->learned[sn] == 0
	    &&   SPELL_FLAG(ctx->skill_table[sn], SF_SECRETSKILL) )
		continue;

	    ++cnt;
       if ( ch->pcdata->learned[sn] >= 100 )
       {
	      pager_printf( ch, "&R%18s %3d%%  &r",
		   ctx->skill_table[sn]->name, ch->pcdata->learned[sn] );
       }
       else
         pager_printf( ch, "&r%18s %3d%%  ",
		   ctx->skill_table[sn]->name, ch->pcdata->learned[sn] );
	    if ( ++col % 3 == 0 )
		send_to_pager( "\n&r", ch );
	}

	if ( col % 3 != 0 )
	    send_to_pager( "\n&r", ch );

    }
    else
    {
	GameContext *ctx = resolve_game_context(ch->game);
	CHAR_DATA *mob;
	int adept;
	bool can_prac = TRUE;

	if ( !IS_AWAKE(ch) )
	{
	    send_to_char( "In your dreams, or what?\n", ch );
	    return;
	}

	for ( mob = ch->in_room->first_person; mob; mob = mob->next_in_room )
	    if ( IS_NPC(mob) && BV_IS_SET(mob->act, ACT_PRACTICE) )
		break;

	if ( !mob )
	{
	    send_to_char( "You can't do that here.\n", ch );
	    return;
	}

	
	sn = skill_lookup( argument );
   
        if ( sn == -1 )
        {
            act( AT_TELL, "$n tells you 'I've never heard of that one...'",
		mob, NULL, ch, TO_VICT );
	    return;
        }
	
	if ( ctx->skill_table[sn]->guild < 0  || ctx->skill_table[sn]->guild >= MAX_ABILITY )
        {
	    act( AT_TELL, "$n tells you 'I cannot teach you that...'",
		mob, NULL, ch, TO_VICT );
	    return;
	}
	
	if ( can_prac &&  !IS_NPC(ch)
	&&   ch->skill_level[ctx->skill_table[sn]->guild] < ctx->skill_table[sn]->min_level )
	{
	    act( AT_TELL, "$n tells you 'You're not ready to learn that yet...'",
		mob, NULL, ch, TO_VICT );
	    return;
	}

	if ( is_name( get_flag_name(skill_tname,ctx->skill_table[sn]->type,SKILL_MAX), CANT_PRAC ) )
	{
	    act( AT_TELL, "$n tells you 'I do not know how to teach that.'",  
		  mob, NULL, ch, TO_VICT );
	    return;
	}

	/*
	 * Skill requires a special teacher
	 */
	if ( ctx->skill_table[sn]->teachers && ctx->skill_table[sn]->teachers[0] != '\0' )
	{
	    buf = std::to_string(mob->pIndexData->vnum);
	    if ( !is_name( buf, ctx->skill_table[sn]->teachers ) )
	    {
		act( AT_TELL, "$n tells you, 'I know not know how to teach that.'",
		    mob, NULL, ch, TO_VICT );
		return;
	    }
	}
        else
        {
                act( AT_TELL, "$n tells you, 'I know not know how to teach that.'",
		    mob, NULL, ch, TO_VICT );
		return;
        }
	
	adept = 20;

        if ( ch->gold < ctx->skill_table[sn]->min_level*10 )
	{
	    buf = str_printf("$n tells you, 'I charge %d credits to teach that. You don't have enough.'", ctx->skill_table[sn]->min_level*10);
	    act( AT_TELL, buf, mob, NULL, ch, TO_VICT );
	    return;
	}

	if ( ch->pcdata->learned[sn] >= adept )
	{
	    buf = str_printf("$n tells you, 'I've taught you everything I can about %s.'",
		ctx->skill_table[sn]->name );
	    act( AT_TELL, buf, mob, NULL, ch, TO_VICT );
	    act( AT_TELL, "$n tells you, 'You'll have to practice it on your own now...'",
		mob, NULL, ch, TO_VICT );
	}
	else
	{
	    ch->gold -= ctx->skill_table[sn]->min_level*10;
	    ch->pcdata->learned[sn] += int_app[get_curr_int(ch)].learn;
	    act( AT_ACTION, "You practice $T.",
		    ch, NULL, ctx->skill_table[sn]->name, TO_CHAR );
	    act( AT_ACTION, "$n practices $T.",
		    ch, NULL, ctx->skill_table[sn]->name, TO_ROOM );
	    if ( ch->pcdata->learned[sn] >= adept )
	    {
		ch->pcdata->learned[sn] = adept;
		act( AT_TELL,
		 "$n tells you. 'You'll have to practice it on your own now...'",
		 mob, NULL, ch, TO_VICT );
	    }
	}
    }
    return;
}

void do_teach( CHAR_DATA *ch, char *argument )
{
    std::string buf;
    int sn;
    std::string arg;
    std::string argumentstr;
    
    if ( IS_NPC(ch) )
	return;

    argumentstr = one_argument(argument, arg);

    if ( argumentstr.empty() )
    {
        send_to_char( "Teach who, what?\n", ch );
	return;
    }
    else
    {
	GameContext *ctx = resolve_game_context(ch->game);
	CHAR_DATA *victim;
	int adept;

	if ( !IS_AWAKE(ch) )
	{
	    send_to_char( "In your dreams, or what?\n", ch );
	    return;
	}
        
        if ( ( victim = get_char_room( ch, arg ) ) == NULL )  
        {
	    send_to_char( "They don't seem to be here...\n", ch );
	    return;
	}
                
        if (IS_NPC(victim))
        {
	    send_to_char( "You can't teach that to them!\n", ch );
	    return;
	}
        
	sn = skill_lookup( argumentstr );
   
        if ( sn == -1 )
        {
            act( AT_TELL, "You have no idea what that is.",
		victim, NULL, ch, TO_VICT );
	    return;
        }
	
	if ( ctx->skill_table[sn]->guild < 0  || ctx->skill_table[sn]->guild >= MAX_ABILITY )
        {
	    act( AT_TELL, "Thats just not going to happen.",
		victim, NULL, ch, TO_VICT );
	    return;
	}
	
	if ( victim->skill_level[ctx->skill_table[sn]->guild] < ctx->skill_table[sn]->min_level )
	{
	    act( AT_TELL, "$n isn't ready to learn that yet.",
		victim, NULL, ch, TO_VICT );
	    return;
	}

	if ( is_name( get_flag_name(skill_tname, ctx->skill_table[sn]->type,SKILL_MAX), CANT_PRAC ) )
	{
	    act( AT_TELL, "You are unable to teach that skill.",  
		  victim, NULL, ch, TO_VICT );
	    return;
	}

	adept = 20;

	if ( victim->pcdata->learned[sn] >= adept )
	{
	    act( AT_TELL, "$n must practice that on their own.", victim, NULL, ch, TO_VICT );
	    return;
	}
	if ( ch->pcdata->learned[sn] < 100 )
	{
	    act( AT_TELL, "You must perfect that yourself before teaching others.", victim, NULL, ch, TO_VICT );
	    return;
	}
	else
	{
	    victim->pcdata->learned[sn] = UMIN(adept,
	        victim->pcdata->learned[sn] + int_app[get_curr_int(ch)].learn);
	    buf = str_printf("You teach %s $T.", victim->name );
	    act( AT_ACTION, buf,
		    ch, NULL, ctx->skill_table[sn]->name, TO_CHAR );
	    buf = str_printf("%s teaches you $T.", ch->name );
	    act( AT_ACTION, buf,
		    victim, NULL, ctx->skill_table[sn]->name, TO_CHAR );
	}
    }
    return;
}


void do_wimpy( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    int wimpy;

    one_argument( argument, arg );

    if ( arg.empty() )
	wimpy = (int) ch->max_hit / 5;
    else
	wimpy = strtoi( arg );

    if ( wimpy < 0 )
    {
	    send_to_char( "Your courage exceeds your wisdom.\n", ch );
	    return;
    }

    if ( wimpy > ch->max_hit )
    {
	    send_to_char( "Such cowardice ill becomes you.\n", ch );
	    return;
    }

    ch->wimpy	= wimpy;
    ch_printf( ch, "Wimpy set to %d hit points.\n", ch->wimpy );
    gmcp_evt_char_status(ch);

    return;
}

//Replacement for do_password that uses SHA-256 instead of crypt. AI/DV 3-12-26
void do_password(CHAR_DATA *ch, char *argument)
{
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    char *pArg;
    char pwdhash[65]; // buffer for SHA-256 hash
    char pwdnewhash[65];
    char cEnd;
    size_t count;

    if (IS_NPC(ch))
        return;

    /* ---------------------- ARG1 ---------------------- */
    pArg = arg1;
    count = 0;
    while (*argument && isspace_utf8(argument))
        UTF8_NEXT(argument);

    cEnd = ' ';
    if (*argument == '\'' || *argument == '"')
        cEnd = *argument++;

    while (*argument != '\0' && count < sizeof(arg1) - 1)
    {
        if (*argument == cEnd)
        {
            argument++;
            break;
        }
        *pArg++ = *argument++;
        count++;
    }
    *pArg = '\0';

    /* ---------------------- ARG2 ---------------------- */
    pArg = arg2;
    count = 0;
    while (*argument && isspace_utf8(argument))
        UTF8_NEXT(argument);

    cEnd = ' ';
    if (*argument == '\'' || *argument == '"')
        cEnd = *argument++;

    while (*argument != '\0' && count < sizeof(arg2) - 1)
    {
        if (*argument == cEnd)
        {
            argument++;
            break;
        }
        *pArg++ = *argument++;
        count++;
    }
    *pArg = '\0';

    /* ---------------------- VALIDATION ---------------------- */
    if (arg1[0] == '\0' || arg2[0] == '\0')
    {
        send_to_char("Syntax: password <old> <new>.\n", ch);
        return;
    }

    /* Hash old password for comparison */
    sha256_hash(arg1, pwdhash);
    if (strcmp(pwdhash, ch->pcdata->pwd) != 0)
    {
        WAIT_STATE(ch, 40);
        send_to_char("Wrong password.  Wait 10 seconds.\n", ch);
        return;
    }

    if (strlen(arg2) < 5)
    {
        send_to_char(
            "New password must be at least five characters long.\n", ch);
        return;
    }

    /* Hash new password */
    sha256_hash(arg2, pwdnewhash);

    /* Disallow tilde in password */
    for (char *p = pwdnewhash; *p != '\0'; p++)
    {
        if (*p == '~')
        {
            send_to_char("New password not acceptable, try again.\n", ch);
            return;
        }
    }

    /* Update character password */
    STR_DISPOSE(ch->pcdata->pwd);
    ch->pcdata->pwd = str_dup(pwdnewhash);

    if (BV_IS_SET(ch->game->get_sysdata()->save_flags, SV_PASSCHG))
        save_char_obj(ch);

    send_to_char("Ok.\n", ch);
}

void do_socials( CHAR_DATA *ch, char *argument )
{
    (void)argument;
    int iHash;
    int col = 0;
    SOCIALTYPE *social;

    GameContext *ctx = resolve_game_context(ch->game);
    set_pager_color( AT_PLAIN, ch );
    for ( iHash = 0; iHash < 27; iHash++ )
	for ( social = ctx->social_index[iHash]; social; social = social->next )
	{
	    pager_printf( ch, "%-12s", social->name );
	    if ( ++col % 6 == 0 )
		send_to_pager( "\n", ch );
	}

    if ( col % 6 != 0 )
	send_to_pager( "\n", ch );
    return;
}


void do_commands( CHAR_DATA *ch, char *argument )
{
    int col;
    bool found;
    int hash;
    CMDTYPE *command;

    GameContext *ctx = resolve_game_context(ch->game);
    col = 0;
    set_pager_color( AT_PLAIN, ch );
    if ( argument[0] == '\0' )
    {
	for ( hash = 0; hash < 126; hash++ )
	    for ( command = ctx->command_hash[hash]; command; command = command->next )
		if ( command->level <  LEVEL_HERO
		&&   command->level <= get_trust( ch )
		&&  command->name && !(command->name[0] == 'm' && command->name[1] == 'p') )
		{
		    pager_printf( ch, "%-12s", command->name );
		    if ( ++col % 6 == 0 )
			send_to_pager( "\n", ch );
		}
	if ( col % 6 != 0 )
	    send_to_pager( "\n", ch );
    }
    else
    {
	found = FALSE;
	for ( hash = 0; hash < 126; hash++ )
	    for ( command = ctx->command_hash[hash]; command; command = command->next )
		if ( command->level <  LEVEL_HERO
		&&   command->level <= get_trust( ch )
		&&  command->name
		&&  !str_prefix(argument, command->name)
		&&  !(command->name[0] == 'm' && command->name[1] == 'p') )
		{
		    pager_printf( ch, "%-12s", command->name );
		    found = TRUE;
		    if ( ++col % 6 == 0 )
			send_to_pager( "\n", ch );
		}

	if ( col % 6 != 0 )
	    send_to_pager( "\n", ch );
	if ( !found )
	    ch_printf( ch, "No command found under %s.\n", argument);
    }
    return;
}


void do_channels( CHAR_DATA *ch, char *argument )
{
    std::string arg;

    one_argument( argument, arg );

    if ( arg.empty() )
    {
	if ( !IS_NPC(ch) && BV_IS_SET(ch->act, PLR_SILENCE) )
	{
	    send_to_char( "You are silenced.\n", ch );
	    return;
	}

	send_to_char( "Channels:", ch );

    if ( get_trust( ch ) > 2 && !NOT_AUTHED( ch ) )
    {
        send_to_char( BV_IS_SET(ch->channels, CHANNEL_AUCTION)
            ? " +AUCTION"
            : " -auction",
            ch );
    }

    send_to_char( BV_IS_SET(ch->channels, CHANNEL_CHAT)
        ? " +CHAT"
        : " -chat",
        ch );
    
    send_to_char( BV_IS_SET(ch->channels, CHANNEL_OOC)
    ? " +OOC"
    : " -ooc",
    ch );

	if ( !IS_NPC( ch ) && ch->pcdata->clan )
	{
 	    send_to_char( BV_IS_SET(ch->channels, CHANNEL_CLAN)
	        ? " +CLAN"
	        : " -clan",
	        ch );
	}
	

	send_to_char( BV_IS_SET(ch->channels, CHANNEL_QUEST)
	    ? " +QUEST"
	    : " -quest", 	    ch );

	send_to_char( BV_IS_SET( ch->channels, CHANNEL_TELLS )
	    ? " +TELLS"
	    : " -tells",
	    ch );

    send_to_char( BV_IS_SET( ch->channels, CHANNEL_VULGAR )
        ? " +VULGAR"
        : " -vulgar",
        ch );

	if ( IS_HERO(ch) )
	{
	    send_to_char( BV_IS_SET(ch->channels, CHANNEL_AVTALK)
		? " +AVATAR"
		: " -avatar",
		ch );
	}

	if ( IS_IMMORTAL(ch) )
	{
	    send_to_char( BV_IS_SET(ch->channels, CHANNEL_IMMTALK)
		? " +IMMTALK"
		: " -immtalk",
		ch );
	}

	send_to_char( BV_IS_SET(ch->channels, CHANNEL_MUSIC)
	    ? " +MUSIC"
	    : " -music",
	    ch );

	send_to_char( BV_IS_SET(ch->channels, CHANNEL_ASK)
	    ? " +ASK"
	    : " -ask",
	    ch );

	send_to_char( BV_IS_SET(ch->channels, CHANNEL_SHOUT)
	    ? " +SHOUT"
	    : " -shout",
	    ch );

	send_to_char( BV_IS_SET(ch->channels, CHANNEL_YELL)
	    ? " +YELL"
	    : " -yell",
	    ch );

	send_to_char( BV_IS_SET(ch->channels, CHANNEL_ARENA)
	    ? " +ARENA"
	    : " -arena",
	    ch );

	if ( IS_IMMORTAL(ch) )
	{
	    send_to_char( BV_IS_SET(ch->channels, CHANNEL_MONITOR)
		? " +MONITOR"
		: " -monitor",
		ch );
	}

	send_to_char( BV_IS_SET(ch->channels, CHANNEL_NEWBIE)
	      	? " +NEWBIE"
		: " -newbie",
		ch );

        send_to_char( BV_IS_SET(ch->channels, CHANNEL_NEWBIEASST)
        ? " +NEWBIEASST"
        : " -newbieasst",
        ch );

	if ( get_trust(ch) >= ch->game->get_sysdata()->log_level )
	{
	    send_to_char( BV_IS_SET(ch->channels, CHANNEL_LOG)
		? " +LOG"
		: " -log",
		ch );

	    send_to_char( BV_IS_SET(ch->channels, CHANNEL_BUILD)
		? " +BUILD"
		: " -build",
		ch );

        send_to_char( BV_IS_SET(ch->channels, CHANNEL_COMM)
        ? " +COMM"
        : " -comm",
        ch );
	}
	send_to_char( ".\n", ch );
    }
    else
    {
        bool fClear;
        bool ClearAll;
        int bit = 0;

        ClearAll = FALSE;

        if (arg.empty())
        {
            send_to_char("Channels -channel or +channel?\n", ch);
            return;
        }

        if (arg[0] == '+')
            fClear = TRUE;
        else if (arg[0] == '-')
            fClear = FALSE;
        else
        {
            send_to_char("Channels -channel or +channel?\n", ch);
            return;
        }

        /* Extract channel name (equivalent to arg+1) */
        std::string chan = arg.substr(1);

        if (chan.empty())
        {
            send_to_char("Set or clear which channel?\n", ch);
            return;
        }

            if ( !str_cmp(chan, "auction"  ) ) bit = CHANNEL_AUCTION;
        else if ( !str_cmp(chan, "chat"     ) ) bit = CHANNEL_CHAT;
        else if ( !str_cmp(chan, "ooc"      ) ) bit = CHANNEL_OOC;
        else if ( !str_cmp(chan, "clan"     ) ) bit = CHANNEL_CLAN;
        else if ( !str_cmp(chan, "quest"    ) ) bit = CHANNEL_QUEST;
        else if ( !str_cmp(chan, "tells"    ) ) bit = CHANNEL_TELLS;
        else if ( !str_cmp(chan, "immtalk"  ) ) bit = CHANNEL_IMMTALK;
        else if ( !str_cmp(chan, "log"      ) ) bit = CHANNEL_LOG;
        else if ( !str_cmp(chan, "build"    ) ) bit = CHANNEL_BUILD;
        else if ( !str_cmp(chan, "avatar"   ) ) bit = CHANNEL_AVTALK;
        else if ( !str_cmp(chan, "monitor"  ) ) bit = CHANNEL_MONITOR;
        else if ( !str_cmp(chan, "newbie"   ) ) bit = CHANNEL_NEWBIE;
        else if ( !str_cmp(chan, "music"    ) ) bit = CHANNEL_MUSIC;
        else if ( !str_cmp(chan, "ask"      ) ) bit = CHANNEL_ASK;
        else if ( !str_cmp(chan, "shout"    ) ) bit = CHANNEL_SHOUT;
        else if ( !str_cmp(chan, "yell"     ) ) bit = CHANNEL_YELL;
        else if ( !str_cmp(chan, "comm"     ) ) bit = CHANNEL_COMM;
        else if ( !str_cmp(chan, "vulgar"   ) ) bit = CHANNEL_VULGAR;
        else if ( !str_cmp(chan, "arena"    ) ) bit = CHANNEL_ARENA;
        else if ( !str_cmp(chan, "newbieasst") ) bit = CHANNEL_NEWBIEASST;
        else if ( !str_cmp(chan, "all"      ) ) ClearAll = TRUE;
        else
        {
            send_to_char("Set or clear which channel?\n", ch);
            return;
        }

	if ( ClearAll )
	{
        auto toggle_chan = [&]( int chan_bit ) {
            if ( fClear )
                BV_SET_BIT( ch->channels, chan_bit );
            else
                BV_REMOVE_BIT( ch->channels, chan_bit );
        };

        if ( get_trust( ch ) > 2 && !NOT_AUTHED( ch ) )
            toggle_chan( CHANNEL_AUCTION );
        toggle_chan( CHANNEL_CHAT );
        toggle_chan( CHANNEL_OOC );
        if ( !IS_NPC( ch ) && ch->pcdata->clan )
            toggle_chan( CHANNEL_CLAN );
        toggle_chan( CHANNEL_QUEST );
        toggle_chan( CHANNEL_TELLS );
        toggle_chan( CHANNEL_VULGAR );
        if ( IS_HERO( ch ) )
            toggle_chan( CHANNEL_AVTALK );
        if ( IS_IMMORTAL( ch ) )
        {
            toggle_chan( CHANNEL_IMMTALK );
            toggle_chan( CHANNEL_MONITOR );
        }
        toggle_chan( CHANNEL_MUSIC );
        toggle_chan( CHANNEL_ASK );
        toggle_chan( CHANNEL_SHOUT );
        toggle_chan( CHANNEL_YELL );
        toggle_chan( CHANNEL_ARENA );
        toggle_chan( CHANNEL_NEWBIE );
        toggle_chan( CHANNEL_NEWBIEASST );
        if ( get_trust( ch ) >= ch->game->get_sysdata()->log_level )
        {
            toggle_chan( CHANNEL_LOG );
            toggle_chan( CHANNEL_BUILD );
            toggle_chan( CHANNEL_COMM );
        }
        }
        else if (fClear)
        {
            BV_SET_BIT (ch->channels, bit);
        } 
        else
        {
            BV_REMOVE_BIT    (ch->channels, bit);
        }

	  send_to_char( "Ok.\n", ch );
    }

    return;
}


/*
 * display WIZLIST file						-Thoric
 */
void do_wizlist( CHAR_DATA *ch, char *argument )
{
    (void)argument;
    set_pager_color( AT_IMMORT, ch );
    show_file( ch, WIZLIST_FILE );
}

/*
 * Contributed by Grodyn.
 */
void do_config( CHAR_DATA *ch, char *argument )
{
    std::string arg;

    if ( IS_NPC(ch) )
	return;

    one_argument( argument, arg );

    set_char_color( AT_WHITE, ch );
    if ( arg.empty() )
    {
        send_to_char( "[ Keyword  ] Option\n", ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_FLEE)
            ? "[+FLEE     ] You flee if you get attacked.\n"
            : "[-flee     ] You fight back if you get attacked.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->pcdata->flags, PCFLAG_NORECALL)
            ? "[+NORECALL ] You fight to the death, link-dead or not.\n"
            : "[-norecall ] You try to recall if fighting link-dead.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_AUTOEXIT)
            ? "[+AUTOEXIT ] You automatically see exits.\n"
            : "[-autoexit ] You don't automatically see exits.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_AUTOLOOT)
            ? "[+AUTOLOOT ] You automatically loot corpses.\n"
            : "[-autoloot ] You don't automatically loot corpses.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_AUTOSAC)
            ? "[+AUTOSAC  ] You automatically sacrifice corpses.\n"
            : "[-autosac  ] You don't automatically sacrifice corpses.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_AUTOGOLD)
            ? "[+AUTOCRED ] You automatically split credits from kills in groups.\n"
            : "[-autocred ] You don't automatically split credits from kills in groups.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->pcdata->flags, PCFLAG_GAG)       
            ? "[+GAG      ] You see only necessary battle text.\n"
            : "[-gag      ] You see full battle text.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->pcdata->flags, PCFLAG_PAGERON)
            ? "[+PAGER    ] Long output is page-paused.\n"
            : "[-pager    ] Long output scrolls to the end.\n"
            , ch );
        
        send_to_char(  BV_IS_SET(ch->act, PLR_BLANK)
            ? "[+BLANK    ] You have a blank line before your prompt.\n"
            : "[-blank    ] You have no blank line before your prompt.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_BRIEF)
            ? "[+BRIEF    ] You see brief descriptions.\n"
            : "[-brief    ] You see long descriptions.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_COMBINE)
            ? "[+COMBINE  ] You see object lists in combined format.\n"
            : "[-combine  ] You see object lists in single format.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->pcdata->flags, PCFLAG_NOINTRO)
            ? "[+NOINTRO  ] You don't see the ascii intro screen on login.\n"
            : "[-nointro  ] You see the ascii intro screen on login.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_PROMPT)
            ? "[+PROMPT   ] You have a prompt.\n"
            : "[-prompt   ] You don't have a prompt.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_TELNET_GA)
            ? "[+TELNETGA ] You receive a telnet GA sequence.\n"
            : "[-telnetga ] You don't receive a telnet GA sequence.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_ANSI)
            ? "[+ANSI     ] You receive ANSI color sequences.\n"
            : "[-ansi     ] You don't receive ANSI colors.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_SOUND)
            ? "[+SOUND     ] You have MSP support.\n"
            : "[-sound     ] You don't have MSP support.\n"
            , ch );


        send_to_char(  BV_IS_SET(ch->act, PLR_SHOVEDRAG)
            ? "[+SHOVEDRAG] You allow yourself to be shoved and dragged around.\n"
            : "[-shovedrag] You'd rather not be shoved or dragged around.\n"
            , ch );

        send_to_char(  BV_IS_SET( ch->pcdata->flags, PCFLAG_NOSUMMON )
            ? "[+NOSUMMON ] You do not allow other players to summon you.\n"
            : "[-nosummon ] You allow other players to summon you.\n"
            , ch );

        send_to_char(  BV_IS_SET( ch->act, PLR_DONTAUTOFUEL )
            ? "[+dontautofuel ] You will not refuel automatically on launch.\n"
            : "[-dontautofuel] You refuel automatically on launch.\n"
            , ch );

        send_to_char(  BV_IS_SET(ch->act, PLR_NICE)
            ? "[+NICE     ] You do not attack other players.\n"
            : "[-nice     ] You may attack other players.\n"
            , ch );

        if ( IS_IMMORTAL( ch ) )
            send_to_char(  BV_IS_SET(ch->act, PLR_ROOMVNUM)
                ? "[+VNUM     ] You can see the VNUM of a room.\n"
                : "[-vnum     ] You do not see the VNUM of a room.\n"
                , ch );

        if ( IS_IMMORTAL( ch ) )
            send_to_char(  BV_IS_SET(ch->act, PLR_AUTOMAP)    /* maps */
                ? "[+MAP      ] You can see the MAP of a room.\n"
                : "[-map      ] You do not see the MAP of a room.\n"
                , ch );

        if ( IS_IMMORTAL( ch) )             /* Added 10/16 by Kuran of SWR */
            send_to_char( BV_IS_SET(ch->pcdata->flags, PCFLAG_ROOM)
                ? "[+ROOMFLAGS] You will see room flags.\n"
                : "[-roomflags] You will not see room flags.\n"
                , ch );
        
        send_to_char(  BV_IS_SET(ch->act, PLR_SILENCE)
            ? "[+SILENCE  ] You are silenced.\n"
            : ""
            , ch );

        send_to_char( !BV_IS_SET(ch->act, PLR_NO_EMOTE)
            ? ""
            : "[-emote    ] You can't emote.\n"
            , ch );

        send_to_char( !BV_IS_SET(ch->act, PLR_NO_TELL)
            ? ""
            : "[-tell     ] You can't use 'tell'.\n"
            , ch );

        send_to_char( !BV_IS_SET(ch->act, PLR_LITTERBUG)
            ? ""
            : "[-litter  ] A convicted litterbug. You cannot drop anything.\n" 	    , ch );
    }
    else
    {
        bool fSet;
        int bit = 0;

        if ( arg[0] == '+' ) fSet = TRUE;
        else if ( arg[0] == '-' ) fSet = FALSE;
        else
        {
            send_to_char( "Config -option or +option?\n", ch );
            return;
        }

        std::string chan = arg.substr(1);

        if (chan.empty())
        {
            send_to_char("Set or clear which channel?\n", ch);
            return;
        }        

        if ( !str_prefix( chan, "autoexit" ) ) bit = PLR_AUTOEXIT;
        else if ( !str_prefix( chan, "autoloot" ) ) bit = PLR_AUTOLOOT;
        else if ( !str_prefix( chan, "autosac"  ) ) bit = PLR_AUTOSAC;
        else if ( !str_prefix( chan, "autocred" ) ) bit = PLR_AUTOGOLD;
        else if ( !str_prefix( chan, "blank"    ) ) bit = PLR_BLANK;
        else if ( !str_prefix( chan, "brief"    ) ) bit = PLR_BRIEF;
        else if ( !str_prefix( chan, "combine"  ) ) bit = PLR_COMBINE;
        else if ( !str_prefix( chan, "prompt"   ) ) bit = PLR_PROMPT;
        else if ( !str_prefix( chan, "telnetga" ) ) bit = PLR_TELNET_GA;
        else if ( !str_prefix( chan, "ansi"     ) ) bit = PLR_ANSI;
        else if ( !str_prefix( chan, "sound"      ) ) bit = PLR_SOUND;
        else if ( !str_prefix( chan, "flee"     ) ) bit = PLR_FLEE;
        else if ( !str_prefix( chan, "nice"     ) ) bit = PLR_NICE;
        else if ( !str_prefix( chan, "shovedrag") ) bit = PLR_SHOVEDRAG;
        else if ( !str_prefix( chan, "dontautofuel") ) bit = PLR_DONTAUTOFUEL;
        else if ( IS_IMMORTAL( ch )
            &&   !str_prefix( chan, "vnum"     ) ) bit = PLR_ROOMVNUM;
        else if ( IS_IMMORTAL( ch )
            &&   !str_prefix( chan, "map"      ) ) bit = PLR_AUTOMAP;     /* maps */

	    if (bit)
        {
          
            if ( fSet )
                BV_SET_BIT    (ch->act, bit);
            else
                BV_REMOVE_BIT (ch->act, bit);
            send_to_char( "Ok.\n", ch );
            return;
        }
        else
        {
            if ( !str_prefix( chan, "norecall" ) ) bit = PCFLAG_NORECALL;
            else if ( !str_prefix( chan, "nointro"  ) ) bit = PCFLAG_NOINTRO;
            else if ( !str_prefix( chan, "nosummon" ) ) bit = PCFLAG_NOSUMMON;
            else if ( !str_prefix( chan, "gag"      ) ) bit = PCFLAG_GAG; 
            else if ( !str_prefix( chan, "pager"    ) ) bit = PCFLAG_PAGERON;
            else if ( !str_prefix( chan, "roomflags") 
                        && (IS_IMMORTAL(ch))) bit = PCFLAG_ROOM;
            else
            {
            send_to_char( "Config which option?\n", ch );
            return;
            }

            if ( fSet )
                BV_SET_BIT    (ch->pcdata->flags, bit);
            else
                BV_REMOVE_BIT (ch->pcdata->flags, bit);

	       send_to_char( "Ok.\n", ch );
            return;
        }
    }

    return;
}


void do_credits( CHAR_DATA *ch, char *argument )
{
  (void)argument;
  do_help( ch, "credits" );
}


extern int top_area;
/* 
 * New do_areas with soft/hard level ranges 
 */

void do_areas( CHAR_DATA *ch, char *argument )
{
    (void)argument;
    AREA_DATA *pArea;

    set_pager_color( AT_PLAIN, ch );
    send_to_pager("\n   Author    |             Area                     | Recommended |  Enforced\n", ch);
    send_to_pager("-------------+--------------------------------------+-------------+-----------\n", ch);

    for ( pArea = resolve_game_context(ch->game)->first_area; pArea; pArea = pArea->next )
	pager_printf(ch, "%-12s | %-36s | %4d - %-4d | %3d - %-3d \n", 
	 	pArea->author, pArea->name, pArea->low_soft_range, 
		pArea->hi_soft_range, pArea->low_hard_range, 
		pArea->hi_hard_range);
    return;
}

void do_afk( CHAR_DATA *ch, char *argument )
{
     (void)argument;
     if ( IS_NPC(ch) )
     return;
     
     if BV_IS_SET(ch->act, PLR_AFK)
     {
    	BV_REMOVE_BIT(ch->act, PLR_AFK);
	send_to_char( "You are no longer afk.\n", ch );
	act(AT_GREY,"$n is no longer afk.", ch, NULL, NULL, TO_ROOM);
     }
     else
     {
	BV_SET_BIT(ch->act, PLR_AFK);
	send_to_char( "You are now afk.\n", ch );
	act(AT_GREY,"$n is now afk.", ch, NULL, NULL, TO_ROOM);
	return;
     }
         
}

void do_slist( CHAR_DATA *ch, char *argument )
{
   int sn, i;//, lFound;
   char skn[MAX_INPUT_LENGTH];

   char skn2[MAX_INPUT_LENGTH];
   std::string arg1;
   std::string arg2;
   std::string argstr;
   int lowlev, hilev;
   int col = 0;
   int ability;
     
   if ( IS_NPC(ch) )
     return;

   argstr = one_argument( argument, arg1 );
   argstr = one_argument( argstr, arg2 );

   lowlev=1;
   hilev=150;

   if (!arg1.empty())
      lowlev=strtoi(arg1);

   if ((lowlev<1) || (lowlev>LEVEL_IMMORTAL))
      lowlev=1;

   if (!arg2.empty())
      hilev=strtoi(arg2);

   if ((hilev<0) || (hilev>=LEVEL_IMMORTAL))
      hilev=LEVEL_HERO;

   if(lowlev>hilev)
      lowlev=hilev;

   set_pager_color( AT_CYAN, ch );
   send_to_pager("SPELL & SKILL LIST\n",ch);
   send_to_pager("------------------\n",ch);

  for ( ability = -1 ; ability < MAX_ABILITY ; ability++ )
  {
   if ( ability == FORCE_ABILITY && ch->top_level <= LEVEL_HERO)
      continue;
   if ( ability >= 0 )
   {
      snprintf(skn2, sizeof(skn2), "** %s **", ability_name[ability] );
      int n = snprintf(skn, sizeof(skn), "\n\t\t\t  %s \n", *skn2 ? skn2 : "");
        if (n < 0 || n >= (int)sizeof(skn))
                skn[sizeof(skn) - 1] = '\0';
   }
   else
      snprintf(skn, sizeof(skn), "\n\t\t\t** General Skills **\n" );
   set_pager_color( AT_CYAN, ch );

   GameContext *ctx = resolve_game_context(ch->game);
   send_to_pager(skn,ch);
   for (i=lowlev; i <= hilev; i++)
   {
//	lFound= 0;
	for ( sn = 0; sn < ctx->top_sn; sn++ )
	{
	    if ( !ctx->skill_table[sn]->name )
		break;

            if ( ctx->skill_table[sn]->guild != ability)
		continue;

	    if ( ch->pcdata->learned[sn] == 0
	    &&   SPELL_FLAG(ctx->skill_table[sn], SF_SECRETSKILL) )
		continue;

	    if(i==ctx->skill_table[sn]->min_level  )
	    {
           set_pager_color( AT_LBLUE, ch );

	        pager_printf(ch, "(%3d) %-18.18s  ",
                       i,  ctx->skill_table[sn]->name );
                if ( ++col == 3 )
                {
                  pager_printf(ch, "\n");
	          col = 0;
	        }
	    }
	}
   }
   if ( col != 0 )
   {
                  pager_printf(ch, "\n");
	          col = 0;   
   }
  }
  return;
}

void do_whois( CHAR_DATA *ch, char *argument)
{
  CHAR_DATA *victim;
  std::string buf;
  char buf2[MAX_STRING_LENGTH]; // used for do_command.

  if( !ch || !ch->in_room || IS_NPC(ch))
    return;

  if(!argument || argument[0] == '\0')
  {
    send_to_char("You must input the name of a player online.\n", ch);
    return;
  }

  buf = "0.";
  buf += argument;
  if( ( victim = get_char_world(ch, buf) ) == NULL )
  {
    send_to_char("No such player online.\n", ch);
    return;
  }

  if(IS_NPC(victim) || !victim->pcdata)
  {
    send_to_char("That's not a player!\n", ch);
    return;
  }

  if( victim->pcdata->whoCloak && ch->top_level < LEVEL_IMMORTAL )
  {
    send_to_char("No such player online.\n", ch);
    return;
  }

  if (IS_GOD(ch))
  {
    ch_printf(ch, "%s is a %s %s",
	victim->name ? victim->name : "(unknown)",
	victim->sex == SEX_MALE ? "male" :
	victim->sex == SEX_FEMALE ? "female" : "neutral",
	get_flag_name(npc_race, victim->race, MAX_NPC_RACE));
    ch_printf(ch, " in room %d.\n",
	victim->in_room ? victim->in_room->vnum : -1);
  }
  else
    ch_printf(ch, "%s.\n",
	victim->name ? victim->name : "(unknown)" );

  if ( victim->pcdata->clan && ( ( ch->pcdata && ch->pcdata->clan
  && ch->pcdata->clan == victim->pcdata->clan )
  || IS_IMMORTAL( ch ) ) )
  {
	if ( victim->pcdata->clan->clan_type == CLAN_CRIME )
	   send_to_char( ", and belongs to the crime family ", ch );
	else if ( victim->pcdata->clan->clan_type == CLAN_GUILD )
	   send_to_char( ", and belongs to the guild ", ch );
	else
	   send_to_char( ", and belongs to organization ", ch );
	send_to_char( victim->pcdata->clan->name ? victim->pcdata->clan->name : "(none)", ch );
  }
  send_to_char( ".\n", ch );

  if(victim->pcdata->homepage && victim->pcdata->homepage[0] != '\0')
    ch_printf(ch, "%s's homepage can be found at %s.\n", 
	victim->name,
	victim->pcdata->homepage);

  if(victim->pcdata->bio && victim->pcdata->bio[0] != '\0')
    ch_printf(ch, "%s's personal bio:\n%s",
	victim->name,
	victim->pcdata->bio);

  if( get_trust( ch ) >= LEVEL_GOD )
  {  
    send_to_char("----------------------------------------------------\n", ch);

    send_to_char("Info for immortals:\n", ch);

    if ( victim->pcdata->authed_by && victim->pcdata->authed_by[0] != '\0' )
	ch_printf(ch, "%s was authorized by %s.\n",
		victim->name, victim->pcdata->authed_by);

    ch_printf(ch, "%s has killed %d mobiles, and been killed by a mobile %d times.\n",
		victim->name, victim->pcdata->mkills, victim->pcdata->mdeaths );
    if ( victim->pcdata->pkills || victim->pcdata->pdeaths )
	ch_printf(ch, "%s has killed %d players, and been killed by a player %d times.\n",
		victim->name, victim->pcdata->pkills, victim->pcdata->pdeaths );
    if ( victim->pcdata->illegal_pk )
	ch_printf(ch, "%s has committed %d illegal player kills.\n",
		victim->name, victim->pcdata->illegal_pk );

    ch_printf(ch, "%s is %shelled at the moment.\n",
	victim->name, 
	(victim->pcdata->release_date == 0) ? "not " : "");

    if(victim->pcdata->release_date != 0)
    {
      const char *rel_time = ctime(&victim->pcdata->release_date);
      ch_printf(ch, "%s was helled by %s, and will be released on %24.24s.\n",
	victim->sex == SEX_MALE ? "He" :
	victim->sex == SEX_FEMALE ? "She" : "It",
        victim->pcdata->helled_by ? victim->pcdata->helled_by : "(unknown)",
	rel_time ? rel_time : "(invalid)");
    }

    if(get_trust(victim) < get_trust(ch))
    {
      int n = snprintf(buf2, sizeof(buf2), "list %s", victim->name ? victim->name : "");
        if (n < 0 || n >= (int)sizeof(buf2))
                buf2[sizeof(buf2) - 1] = '\0';
      do_comment(ch, buf2);
    }

    if(BV_IS_SET(victim->act, PLR_SILENCE) || BV_IS_SET(victim->act, PLR_NO_EMOTE) 
    || BV_IS_SET(victim->act, PLR_NO_TELL) )
    {
      buf = "This player has the following flags set:";
      if(BV_IS_SET(victim->act, PLR_SILENCE)) 
        buf += " silence";
      if(BV_IS_SET(victim->act, PLR_NO_EMOTE)) 
        buf += " noemote";
      if(BV_IS_SET(victim->act, PLR_NO_TELL) )
        buf += " notell";
      buf += ".\n";
      send_to_char(buf, ch);
    }
    if ( victim->desc && victim->desc->host && victim->desc->host[0]!='\0' )   /* added by Gorog */
    {
      buf = str_printf("%s's IP info: %s ",
          victim->name ? victim->name : "(unknown)",
          victim->desc->hostip ? victim->desc->hostip : "(unknown)");
      if (get_trust(ch) > LEVEL_GOD)
      {
        buf  += str_printf("%s", victim->desc->user ? victim->desc->user : "(unknown)");
        buf += "@";
        buf += victim->desc->host;
      }
      buf += "\n";
      send_to_char(buf, ch);
    }
    if (get_trust(ch) >= LEVEL_GOD && get_trust(ch) >= get_trust( victim ) && victim->pcdata )
    {
        buf = str_printf("Email: %s\n" , victim->pcdata->email ? victim->pcdata->email : "(none)" );
        send_to_char(buf, ch);
    }
  }
}

void do_pager( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    
    if ( IS_NPC(ch) )
        return;
    one_argument(argument, arg);
    if ( arg.empty() )
    {
        if ( BV_IS_SET(ch->pcdata->flags, PCFLAG_PAGERON) )
        do_config(ch, "-pager");
        else
        do_config(ch, "+pager");
        return;
    }
    if ( !is_number(arg) )
    {
        send_to_char( "Set page pausing to how many lines?\n", ch );
        return;
    }
    ch->pcdata->pagerlen = strtoi(arg);
    if ( ch->pcdata->pagerlen < 5 )
        ch->pcdata->pagerlen = 5;
    ch_printf( ch, "Page pausing set to %d lines.\n", ch->pcdata->pagerlen );
    return;
}

void do_showstatistic_web( CHAR_DATA *ch, char *argument )
{
//  PC_DATA *pcdata;
    CHAR_DATA *raceCh;
    int race, plrclass = -1, iR, iC, iC2;
    bool chk_race = FALSE;
    FILE *whoout;
    std::string arg_str = argument ? argument : "";

    if ( !ch || !ch->game )
    {
        bug( "do_showstatistic_web: NULL ch or game" );
        return;
    }

    whoout = fopen( WEBWHO_FILE, "w" );

    if( !whoout )
    {
        bug( "fopen: WEBWHO won't open" );
        return;
    }

    race = get_race_from_name( arg_str );
    if ( race < 0 )
      plrclass = get_class_from_name( arg_str );
    else
      chk_race = TRUE;
      
    if( (chk_race && (race < 0 || race >= MAX_RACE))
     || (!chk_race && (plrclass < 0 || plrclass >= MAX_ABILITY)) )
    {
    	fprintf( whoout, "No such race or class\n" );
    	FCLOSE( whoout );
    	return;
    }

    if ( race == RACE_GOD )
    {
        fprintf( whoout, "Gods are indefeasible\n" );
        FCLOSE( whoout );
        return;
    }

    CREATE( raceCh, CHAR_DATA, 1 );
    raceCh->game = ch->game;
    raceCh->top_level = 1;
    raceCh->trust = 0;
    raceCh->pcdata = new PC_DATA();
    raceCh->in_room = get_room_index( ROOM_VNUM_LIMBO );
    raceCh->perm_str = 20;
    raceCh->perm_int = 20;
    raceCh->perm_wis = 20;
    raceCh->perm_dex = 20;
    raceCh->perm_con = 20;
    raceCh->perm_cha = 20;
    raceCh->perm_lck = 3;

    if( chk_race )
       raceCh->race = race;
    else
    {
       raceCh->main_ability = plrclass;
       raceCh->race = 0;
    }

    raceCh->perm_str	 += race_table[raceCh->race].str_plus;
    raceCh->perm_int	 += race_table[raceCh->race].int_plus;
    raceCh->perm_wis	 += race_table[raceCh->race].wis_plus;
    raceCh->perm_dex	 += race_table[raceCh->race].dex_plus;
    raceCh->perm_con	 += race_table[raceCh->race].con_plus;
    raceCh->perm_cha	 += race_table[raceCh->race].cha_plus;

    if( chk_race )
    {
	fprintf( whoout, "&R%s Statistics\n", race_table[race].race_name );
	fprintf( whoout, "&cStr: &C%d  &cWis: &C%d  &cInt: &C%d  &cDex: &C%d  &cCon: &C%d  &cCha: &C%d\n", 
	         raceCh->perm_str, raceCh->perm_wis, raceCh->perm_int, 
	         raceCh->perm_dex, raceCh->perm_con, raceCh->perm_cha );
    	for( iC = 0; iC < MAX_ABILITY; iC++ )
    	{
    	  if( iC == FORCE_ABILITY )
    	    continue;
    	  raceCh->main_ability = iC;
    	  fprintf( whoout, "\n&c%-20s &B| &C", ability_name[iC] );
    	  for( iC2 = 0; iC2 < MAX_ABILITY; iC2++ )
    	  {
    	  if( iC2 == FORCE_ABILITY )
    	    continue;
    	  if( iC2 == COMMANDO_ABILITY )
    	    continue;

    	   if( iC2 == SMUGGLING_ABILITY )
    	    fprintf( whoout, "%-3d+ &B| &C", max_level( raceCh, iC2 ) );
	   else    	   
    	    fprintf( whoout, "%-3d &B| &C", max_level( raceCh, iC2 ) );
    	  }
    	}
    }
    else
    {
	fprintf( whoout, "&R%s Statistics\n", ability_name[plrclass]);
    	
    	for( iR = 0; iR < MAX_RACE; iR++ )
    	{
    	  raceCh->race = iR;
          raceCh->perm_str = 20 + race_table[raceCh->race].str_plus;
          raceCh->perm_int = 20 + race_table[raceCh->race].int_plus;
          raceCh->perm_wis = 20 + race_table[raceCh->race].wis_plus;
          raceCh->perm_dex = 20 + race_table[raceCh->race].dex_plus;
          raceCh->perm_con = 20 + race_table[raceCh->race].con_plus;
          raceCh->perm_cha = 20 + race_table[raceCh->race].cha_plus;
    	  fprintf( whoout, "\n&c%-20s &B| &C", race_table[iR].race_name );
    	  for( iC2 = 0; iC2 < FORCE_ABILITY; iC2++ )
    	  {
    	   if( iC2 == SMUGGLING_ABILITY )
    	    fprintf( whoout, "%-3d+ &B| &C", max_level( raceCh, iC2 ) );
	   else
    	    fprintf( whoout, "%-3d &B| &C", max_level( raceCh, iC2 ) );
    	  }
    	}
    }
    FCLOSE( whoout );
    delete( raceCh->pcdata );    
    DISPOSE( raceCh );
}


void do_showstatistic( CHAR_DATA *ch, char *argument )
{
//  PC_DATA *pcdata;
    CHAR_DATA *raceCh;
    int race, plrclass = -1, iR, iC, iC2;
    bool chk_race = FALSE;
    std::string buf, buf2;
    std::string arg_str = argument ? argument : "";

    if ( !ch )
        return;

    if( !ch->pcdata )
    {
      do_showstatistic_web( ch, argument );
      return;
    }

    race = get_race_from_name( arg_str );
    if ( race < 0 )
      plrclass = get_class_from_name( arg_str );
    else
      chk_race = TRUE;
      
    if( (chk_race && (race < 0 || race >= MAX_RACE))
     || (!chk_race && (plrclass < 0 || plrclass >= MAX_ABILITY)) )
    {
    	send_to_char( "No such race or class.\n", ch );
    	return;
    }

    if ( race == RACE_GOD )
    {
        send_to_char("Gods are indefeasible...\n",ch);
        return;
    }

    CREATE( raceCh, CHAR_DATA, 1 );
    raceCh->game = ch->game;
    raceCh->top_level = 1;
    raceCh->trust = 0;
    raceCh->pcdata = new PC_DATA();
    raceCh->in_room = get_room_index( ROOM_VNUM_LIMBO );
    raceCh->perm_str = 20;
    raceCh->perm_int = 20;
    raceCh->perm_wis = 20;
    raceCh->perm_dex = 20;
    raceCh->perm_con = 20;
    raceCh->perm_cha = 20;
    raceCh->perm_lck = 3; 
    if( chk_race )
       raceCh->race = race;
    else
    {
       raceCh->main_ability = plrclass;
       raceCh->race = 0;
    }

    raceCh->perm_str	 += race_table[raceCh->race].str_plus;
    raceCh->perm_int	 += race_table[raceCh->race].int_plus;
    raceCh->perm_wis	 += race_table[raceCh->race].wis_plus;
    raceCh->perm_dex	 += race_table[raceCh->race].dex_plus;
    raceCh->perm_con	 += race_table[raceCh->race].con_plus;
    raceCh->perm_cha	 += race_table[raceCh->race].cha_plus;

    if( chk_race )
    {
	buf = str_printf("&R%s Statistics\n", race_table[race].race_name );
    	send_to_pager( buf, ch );
	buf = str_printf("&cStr: &C%d  &cWis: &C%d  &cInt: &C%d  &cDex: &C%d  &cCon: &C%d  &cCha: &C%d\n", 
	         raceCh->perm_str, raceCh->perm_wis, raceCh->perm_int, 
	         raceCh->perm_dex, raceCh->perm_con, raceCh->perm_cha );
    	send_to_pager( buf, ch );

    	for( iC = 0; iC < MAX_ABILITY; iC++ )
    	{
    	  if( iC == FORCE_ABILITY )
    	    continue;
    	  raceCh->main_ability = iC;
    	  buf = str_printf("\n&c%-20s &B| &C", ability_name[iC] );
    	  for( iC2 = 0; iC2 < MAX_ABILITY; iC2++ )
    	  {
    	  if( iC2 == FORCE_ABILITY )
    	    continue;
    	  if( iC2 == COMMANDO_ABILITY )
    	    continue;

    	   if( iC2 == SMUGGLING_ABILITY )
    	    buf2 = str_printf("%-3d+ &B| &C", max_level( raceCh, iC2 ) );
	   else    	   
    	    buf2 = str_printf("%-3d &B| &C", max_level( raceCh, iC2 ) );

   	   buf += buf2;
    	  }
	  send_to_pager( buf, ch );
    	}
    }
    else
    {
	buf = str_printf("&R%s Statistics\n", ability_name[plrclass]);
    	send_to_pager( buf, ch );
    	
    	for( iR = 0; iR < MAX_RACE; iR++ )
    	{
    	  raceCh->race = iR;
          raceCh->perm_str = 20 + race_table[raceCh->race].str_plus;
          raceCh->perm_int = 20 + race_table[raceCh->race].int_plus;
          raceCh->perm_wis = 20 + race_table[raceCh->race].wis_plus;
          raceCh->perm_dex = 20 + race_table[raceCh->race].dex_plus;
          raceCh->perm_con = 20 + race_table[raceCh->race].con_plus;
          raceCh->perm_cha = 20 + race_table[raceCh->race].cha_plus;
    	  buf = str_printf("\n&c%-20s &B| &C", race_table[iR].race_name );
    	  for( iC2 = 0; iC2 < FORCE_ABILITY; iC2++ )
    	  {
    	   if( iC2 == SMUGGLING_ABILITY )
    	    buf2 = str_printf("%-3d+ &B| &C", max_level( raceCh, iC2 ) );
	   else
    	    buf2 = str_printf("%-3d &B| &C", max_level( raceCh, iC2 ) );
    	   buf += buf2;
    	  }
	  send_to_pager( buf, ch );
    	}
    }
    delete( raceCh->pcdata );    
    DISPOSE( raceCh );
}

/* Find non-existant help files. -Sadiq */
void do_nohelps(CHAR_DATA *ch, char *argument)
{
  CMDTYPE *command;
  AREA_DATA *tArea;
  std::string arg;
  int hash, col=0, sn=0;
  
   one_argument( argument, arg );

   if(!IS_IMMORTAL(ch) || IS_NPC(ch) )
    {
	send_to_char("Huh?\n", ch);
	return;
    }

   if ( arg.empty() || !str_cmp(arg, "all") )
   {
      do_nohelps(ch, "commands");
      send_to_char( "\n", ch);
      do_nohelps(ch, "skills");
      send_to_char( "\n", ch);
      do_nohelps(ch, "areas");
      send_to_char( "\n", ch);
      return;
   }
  
  if(!str_cmp(arg, "commands") )
  {
    send_to_char("&C&YCommands for which there are no help files:\n\n", ch);

    GameContext *ctx = resolve_game_context(ch->game);
    for ( hash = 0; hash < 126; hash++ )
     {
       for ( command = ctx->command_hash[hash]; command; command = command->next )
	{
	      	if(!get_help(ch, command->name) )
	      	{
	   	  ch_printf(ch, "&W%-19s ", command->name);
	   	  if ( ++col % 4 == 0 )
	   	      {
			send_to_char( "\n", ch );
		      }
	      	}
	}
      }

	send_to_char("\n", ch);
	return;
   }

   if(!str_cmp(arg, "skills") || !str_cmp(arg, "spells") )
   {
     GameContext *ctx = resolve_game_context(ch->game);
     send_to_char("&CSkills/Spells for which there are no help files:\n\n", ch);
   
     for ( sn = 0; sn < ctx->top_sn && ctx->skill_table[sn] && ctx->skill_table[sn]->name; sn++ )
     {
   	if ( sn == 0 && !str_cmp(ctx->skill_table[sn]->name, "reserved") )
   	   continue;
   	if(!get_help(ch, ctx->skill_table[sn]->name))
   	{
   	   ch_printf(ch, "&W%-22s ", ctx->skill_table[sn]->name);
   	   if ( ++col % 3 == 0 )
   	     {
   	     	send_to_char("\n", ch);
   	     }
   	}
     }
       
	send_to_char("\n", ch);	
	return;
   }

   if(!str_cmp(arg, "areas") )
   {
        send_to_char("&GAreas for which there are no help files:\n\n", ch);
   
        for (tArea = resolve_game_context(ch->game)->first_area; tArea;tArea = tArea->next)
        {
    	  if(!get_help(ch, tArea->name) )
    	   {
    	      ch_printf(ch, "&W%-38s ", tArea->name);
    	      if ( ++col % 2 == 0 )
    	       {
    	     	send_to_char("\n", ch);
    	       }
    	   }
        }

	   send_to_char( "\n", ch);
	   return;
    }

	send_to_char("Syntax:  nohelps <all|areas|commands|skills>\n", ch);
	return;
}

