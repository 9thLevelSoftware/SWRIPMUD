 /***************************************************************************
 *                   Star Wars: Rise in Power MUD Codebase                  *
 *--------------------------------------------------------------------------*
 * SWRiP Code Additions and changes from the SWReality and Smaug Code       *
 * copyright (c) 2001 by Mark Miller (Darrik Vequir)                        *
 *
 * This is a new automated arena for Smaug 1.4.
 * You can do anything you want with this code, I hope it will be
 * compatible with the DOS version.
 *
 * INSTALLATION:
 * Add to mud.h
 * in pc_data ...
 * char *     betted_on;
 * int 	      bet_amt;
 * down at the bottom of mud.h with all the rest of this stuff ...
 * #define GET_BETTED_ON(ch)    ((ch)->betted_on)
 * #define GET_BET_AMT(ch) ((ch)->bet_amt)
 *
 * change around the Makefile to include this file,
 * You also have to set the room flags in the limbo.are for the arena.
 * The arena bit is 67108864 (It's not included in the help roomflags)
 * This snippet is based on the ROM arena snippet by Kevin Hoogheem
 * It was ported to SMAUG1.4 by LrdElder
 * If you have any cool additions or questions just e-mail me at
 * tdison@swetland.net - LrdElder 10/24/98
 * Bugs fixed made for Star Wars: Rise in Power by Ulysses and Darrik Vequir
 */
 
#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <charconv>
#include "mud.h"
#include "bet.h"

#define PREP_START  42   /* vnum of first prep room */
#define PREP_END    43   /* vnum of last prep room */
#define ARENA_START number_range( 29, 41)    /* vnum of first real arena room*/
#define ARENA_END   41   /* vnum of last real arena room*/
#define HALL_FAME_FILE  SYSTEM_DIR "halloffame.lst"
#define ARENA_MAXBET 1000
struct hall_of_fame_element 
{
   char name[MAX_INPUT_LENGTH+1];
   time_t date;
   int award;
   struct  hall_of_fame_element *next;
};

struct struct_gladiator
{
  GameContext *game = NULL;
	CHAR_DATA *ch;
	sh_int prev_hit;
	sh_int prev_move;
	sh_int prev_mana;
	sh_int place;
	struct struct_gladiator *next;
};


/*void sportschan(char *)*/
void start_arena(GameContext *game);
void show_jack_pot(GameContext *game);
void do_game(GameContext *game);
void find_game_winner(GameContext *game);
void do_end_game(GameContext *game);
void start_game(GameContext *game);
void silent_end(GameContext *game);
void write_fame_list(GameContext *game);
void write_one_fame_node(FILE * fp, struct hall_of_fame_element * node);
void load_hall_of_fame(GameContext *game);
void find_bet_winners(CHAR_DATA *winner);
void reset_bets(GameContext *game);
struct hall_of_fame_element *fame_list = NULL;
struct struct_gladiator *gladiators  = NULL;

int ppl_challenged = 0;
int in_start_arena = 0;
int start_time;
int game_length;
int lo_lim;
int hi_lim;
int time_to_start;
int time_left_in_game;
int arena_pot;
int bet_pot;
int barena = 0;
int num_gladiators = 0;


void arena_cleanup_char(CHAR_DATA *ch);

void do_bet(CHAR_DATA *ch, char *argument)
{
    if (!ch || IS_NPC(ch))
        return;
    if (!ch->in_room || IN_ARENA(ch))
    {
        send_to_char("Arena players can not make bets.\n", ch);
        return;
    }
    if (GET_BET_AMT(ch) > 0)
    {
        send_to_char("Sorry you have already bet.\n", ch);
        return;
    }
    if (!in_start_arena && !ppl_challenged)
    {
        send_to_char("Betting is closed until the next arena opens.\n", ch);
        return;
    }

    std::string name, amount;
    const std::string rest = one_argument(argument ? argument : "", name);
    if (name.empty() || !one_argument(rest, amount).empty() || amount.empty())
    {
        send_to_char("Usage: bet <player> <amt>\n", ch);
        return;
    }

    CHAR_DATA *target = get_char_world(ch, name);
    if (!target || target == ch || IS_NPC(target) || !IN_ARENA(target))
    {
        send_to_char("Sorry that person is not an arena player.\n", ch);
        return;
    }

    const int wager = parsebet(bet_pot, amount);
    if (wager <= 0)
    {
        send_to_char("Bet some gold why dont you!\n", ch);
        return;
    }
    if (wager > ch->gold)
    {
        send_to_char("You don't have that much money!\n", ch);
        return;
    }
    const int contribution = wager / 2;
    if (wager > ARENA_MAXBET || contribution > INT_MAX - arena_pot || contribution > INT_MAX - bet_pot)
    {
        send_to_char("Sorry the house will not accept that much.\n", ch);
        return;
    }

    GET_BETTED_ON(ch) = target;
    GET_BET_AMT(ch) = wager;
    ch->gold -= wager;
    arena_pot += contribution;
    bet_pot += contribution;
    ch_printf(ch, "You place %d credits on %s.\n", wager, target->name);
    to_channel(str_printf("%s has placed %d credits on %s.", ch->name, wager, target->name),
               CHANNEL_ARENA, "&RArena&W", 5);
}

void do_arena(CHAR_DATA *ch, char *argument)
{
 std::string buf;
 struct struct_gladiator *gladiator_node;
 (void)argument;
 if (IS_NPC(ch))
 {
   send_to_char("Mobs cant play in the arena.\n",ch);
   return;
 }

 if(!in_start_arena)
 {
   send_to_char("The killing fields are closed right now.\n", ch);
   return;
 }
 
 if(ch->top_level < lo_lim)
 {
   buf = "Sorry but you must be at least level " + std::to_string(lo_lim) + " to enter this arena.\n";
   send_to_char(buf, ch);
   return;	
 }
 
 if( ch->top_level > hi_lim)
 {
    send_to_char("This arena is for lower level characters.\n", ch);
    return;
 } 
 
 if( !ch->in_room )
    return;

 if(BV_IS_SET(ch->in_room->room_flags, ROOM_ARENA))
 { 
    send_to_char("You are in the arena already\n",ch);
    return;
 }	
 else
 {
    act(AT_RED, "$n has been whisked away to the killing fields.", ch, NULL, NULL, TO_ROOM);
    ch->retran = ch->in_room->vnum;
    char_from_room(ch);
    char_to_room(ch, get_room_index(PREP_START)); 
    act(AT_WHITE,"$n is dropped from the sky.", ch, NULL, NULL, TO_ROOM);
    send_to_char("You have been taken to the killing fields\n",ch);
    do_look(ch, "auto");
    buf = std::string(ch->name) + " has joined the blood bath.";
    to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
    send_to_char(buf, ch);
    CREATE(gladiator_node, struct struct_gladiator, 1);
    gladiator_node->game = ch->game;
    gladiator_node->ch = ch;
    gladiator_node->prev_hit = ch->hit;
    gladiator_node->prev_move = ch->move;
    gladiator_node->prev_mana = ch->mana;
    gladiator_node->place = 0;                  //0 means still in it
    gladiator_node->next = gladiators;
    gladiators = gladiator_node; 
    num_gladiators++;
    return;
  }
}

void do_marena(CHAR_DATA *ch, char *argument)
{
 std::string buf;
 struct struct_gladiator *gladiator_node;
 CHAR_DATA *mob;
 std::string arg;

 std::string argstr = argument;
 one_argument( argstr, arg );
 if ( arg.empty() ) {
   send_to_char( "marena whom?\n", ch );
   return;
 }
 if ( arg[0] != '\'' && arg[0] != '"' && argstr.length() > arg.length() )
   arg = argstr;

 if ( ( mob = get_char_world( ch, arg ) ) == NULL ) {
        send_to_char( "They aren't here.\n", ch );
        return;
 }

 if (!IS_NPC(mob)) {
   send_to_char("You can not marena a player.\n",ch);
   return;
 }

 if(!in_start_arena)
 {
   send_to_char("The killing fields are closed right now.\n", ch);
   return;
 }

 if ( !mob->in_room )
 {
    send_to_char( "They aren't in a room.\n", ch );
    return;
 }

 if ( IN_ARENA(mob) )
 {
    send_to_char( "That mobile is already in the arena.\n", ch );
    return;
 }
 else
 {
    act(AT_RED, "$n has been whisked away to the killing fields.", mob, NULL, NULL, TO_ROOM);
    buf = str_printf("%s has been whisked away to the killing fields.\n",mob->name);
    send_to_char(buf,ch);
  
    mob->retran = mob->in_room->vnum;
    char_from_room(mob);
    char_to_room(mob, get_room_index(PREP_START));
    act(AT_WHITE,"$n is dropped from the sky.", mob, NULL, NULL, TO_ROOM);
    send_to_char("You have been taken to the killing fields\n",mob);
    do_look(mob, "auto");
    buf = str_printf("%s has joined the blood bath.", mob->name);
    to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
    send_to_char(buf, mob);
    CREATE(gladiator_node, struct struct_gladiator, 1);
    gladiator_node->game = ch->game;
    gladiator_node->ch = mob;
    gladiator_node->prev_hit = mob->hit;
    gladiator_node->prev_move = mob->move;
    gladiator_node->prev_mana = mob->mana;
    gladiator_node->place = 0;                  //0 means still in it
    gladiator_node->next = gladiators;
    gladiators = gladiator_node;
    num_gladiators++;
    return;
  }
}

void do_chaos(CHAR_DATA *ch, char *argument)
{
    if (!ch)
        return;
    if (num_gladiators > 0 || in_start_arena || ppl_challenged || time_left_in_game > 0)
    {
        send_to_char("The arena is already in use!\n", ch);
        return;
    }

    std::string lower, upper, delay, length, purse;
    std::string rest = one_argument(argument ? argument : "", lower);
    rest = one_argument(rest, upper);
    rest = one_argument(rest, delay);
    rest = one_argument(rest, length);
    rest = one_argument(rest, purse);

    int low, high, hours, duration, jackpot = 0;
    auto parse = [](const std::string &value, int &parsed) {
        const char *end = value.data() + value.size();
        const auto result = std::from_chars(value.data(), end, parsed);
        return result.ec == std::errc{} && result.ptr == end;
    };
    if (!rest.empty() || !parse(lower, low) || !parse(upper, high) || !parse(delay, hours)
        || !parse(length, duration) || (!purse.empty() && !parse(purse, jackpot)))
    {
        send_to_char("Usage: chaos lo hi start_delay length [purse]\n", ch);
        return;
    }
    if (low < 0 || high > LEVEL_IMPLEMENTOR || low >= high || hours <= 0 || duration <= 0 || jackpot < 0)
    {
        send_to_char("Choose an increasing level range, positive delay and length, and a nonnegative purse.\n", ch);
        return;
    }

    lo_lim = low;
    hi_lim = high;
    start_time = time_to_start = hours;
    game_length = duration;
    arena_pot = jackpot;
    in_start_arena = 1;
    time_left_in_game = 0;
    bet_pot = 0;
    barena = 1;
    ch_printf(ch, "LowLim %d HiLim %d Delay %d Length %d\n", low, high, hours, duration);
    start_arena(ch->game);
}

// Modernized s printf - AI/DV 3-13-26
void start_arena(GameContext *game)
{
    std::string buf1;
    std::string buf2;

    if (!ppl_challenged)
    {
        if (time_to_start == 0)
        {
            in_start_arena = 0;
            show_jack_pot(game);
            time_left_in_game = game_length;
            start_game(game);
        }
        else
        {
            // Killing Fields message
            buf1 = str_printf("&WThe Killing Fields are open to levels &R%d &Wthru &R%d\n", lo_lim, hi_lim);
            buf2 = "The killing fields are open.\n";

            // Append time-to-start

            if (time_to_start > 1)
            {
                buf1 += str_printf("%d &Whours to start\n", time_to_start);
                buf2 += str_printf("&R%d &Whours to start\n", time_to_start);
            }
            else
            {
                buf1 += "1 &Whour to start\n";
                buf2 += "&R1 &Whour to start\n";
            }

            // Final instructions / betting
            buf1 += "Type &Rarena &Wto enter.\n";
            buf2 += "Place your bets!!!\n";

            to_channel(buf1, CHANNEL_ARENA, "&RArena&W", lo_lim);
            to_channel(buf2, CHANNEL_ARENA, "&RArena&W", 5);

            time_to_start--;
        }
    }
    else
    {
        if (time_to_start == 0)
        {
            ppl_challenged = 0;
            show_jack_pot(game);
            time_left_in_game = 5;
            start_game(game);
        }
        else
        {
            buf1 = str_printf("The duel will start in %d %s. Place your bets!",
                     time_to_start,
                     time_to_start > 1 ? "hours" : "hour");
            to_channel(buf1, CHANNEL_ARENA, "&RArena&W", 5);
            time_to_start--;
        }
    }
}

void start_game(GameContext *game)
{
  struct struct_gladiator *g;    
  for (g = gladiators; g; g=g->next) {
    if (g->ch == NULL)
      continue;
    if (g->ch->in_room && BV_IS_SET(g->ch->in_room->room_flags, ROOM_ARENA)) {
      send_to_char("\nThe floor falls out from below, dropping you in the arena.\n", g->ch);
      char_from_room(g->ch);
      char_to_room(g->ch, get_room_index( ARENA_START));
      do_look(g->ch,"auto");
    }
  }
  do_game(game);
}

void do_game(GameContext *game)
{
  struct struct_gladiator *g;
  int count;
  std::string buf;
  
  if(!in_start_arena && num_gladiators == 1)
  {
    ppl_challenged = 0;
    find_game_winner(game);
    num_gladiators = 0;
    time_left_in_game = 0;
    return;
  }
  else if(!in_start_arena && time_left_in_game == 0)
  {
    do_end_game(game);
    return;
  }
  else if(!in_start_arena  && num_gladiators == 0)
  {
    num_gladiators = 0;
    ppl_challenged = 0;
    silent_end(game);
    return;
  }
  else if(!in_start_arena && time_left_in_game == 1)
  {
    buf = str_printf("With 1 hour left in the game there are %d players left.",
                  num_gladiators);
    to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
  }
  else if(!in_start_arena && (time_left_in_game <= 4 || time_left_in_game % 5))
  {
    buf = str_printf("With %d hours left in the game there are %d players left.",
            time_left_in_game, num_gladiators);
    to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
  }
  time_left_in_game--;
  count = 0;
  for (g=gladiators; g; g=g->next) 
    if (g->ch && g->place == 0)
      count++;
  num_gladiators = count;
}

static int award_arena_credits(CHAR_DATA *ch, int amount)
{
  const int award = std::min<long long>(amount, static_cast<long long>(INT_MAX) - ch->gold);
  ch->gold += award;
  return award;
}

void find_game_winner(GameContext *game)
{
  std::string buf;
//char buf2[MAX_INPUT_LENGTH];
  CHAR_DATA *i;
  struct struct_gladiator *g;
  struct hall_of_fame_element *fame_node;
          
  for(g=gladiators;g;g=g->next) {
    if (g->ch == NULL)
      continue;
    i = g->ch;
    if (i->in_room && BV_IS_SET(i->in_room->room_flags,ROOM_ARENA) && !IS_IMMORTAL(i) &&
	i->hit > 0 && g->place == 0) {
      remove_from_arena(i);
      if (char_died(i))
        break;
      if(time_left_in_game == 1) {
               buf = str_printf("After 1 hour of battle %s is declared the winner",i->name);
               to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
      } else {
               buf = str_printf("After %d hours of battle %s is declared the winner",
                     game_length - time_left_in_game, i->name);
               to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
      }

      const int award = award_arena_credits(i, arena_pot / 2);
      buf = str_printf("You have been awarded %d credits for winning the arena\n", award);
      send_to_char(buf, i);
      log_printf("%s awarded %d credits for winning arena", i->name, award);
      CREATE(fame_node, struct hall_of_fame_element, 1);
      snprintf(fame_node->name, sizeof(fame_node->name), "%s", i->name ? i->name : "");
      fame_node->date = time(0);
      fame_node->award = award;
      fame_node->next = fame_list;
      fame_list = fame_node;
      write_fame_list(game);
      find_bet_winners(i);
      ppl_challenged = 0;
      break;

    } 
  }
  reset_bets(game);
  g = gladiators;
  while(gladiators) {
     g=gladiators;
     gladiators=gladiators->next;
     DISPOSE(g);
  }
  gladiators = NULL;
}

void show_jack_pot(GameContext *game)
{
  std::string buf1;
  std::string buf2;
  std::string buf3;    
  (void)game;
  buf1 = "\nLets get ready to RUMBLE!!!!!!!!\n";
  buf2 = str_printf("%sThe jack pot for this arena is %d credits\n",
  buf1.c_str(), arena_pot);
  buf3 = str_printf("%s%d credits have been bet on this arena.\n",buf2.c_str(), bet_pot);
  to_channel(buf3,CHANNEL_ARENA,"&RArena&W",5);
                    
}

void silent_end(GameContext *game)
{
  std::string buf;
  struct struct_gladiator *g;
  ppl_challenged = 0;
  in_start_arena = 0;
  start_time = 0;
  game_length = 0;
  time_to_start = 0;
  time_left_in_game = 0;
  arena_pot = 0;
  bet_pot = 0;
  buf = "It looks like no one was brave enough to enter the Arena.";
  to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
  reset_bets(game);
  g = gladiators;
  while(gladiators) {
     g=gladiators;
     gladiators=gladiators->next;
     DISPOSE(g);
  }
  gladiators = NULL;
}
       
void do_end_game(GameContext *game)
{
  std::string buf;
  struct struct_gladiator *g;
  CHAR_DATA *i;
      
  for(g = gladiators; g ; g = g->next) {
       i = g->ch;

       if (i == NULL)
         continue;

       if (i->in_room && BV_IS_SET(i->in_room->room_flags, ROOM_ARENA))
       {
          remove_from_arena(i);
       }
     }
     buf = str_printf("After %d hours of battle the Match is a draw",game_length);
     to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
     time_left_in_game = 0;
     ppl_challenged = 0;
     reset_bets(game);
     g = gladiators;
     while(gladiators) {
       g=gladiators;
       gladiators=gladiators->next;
       DISPOSE(g);
     }
     gladiators = NULL;

}                                                                                                                                                                  
                                                                                                        
                                                      
void do_awho(CHAR_DATA *ch, char *argument)
{
  struct struct_gladiator *g;
  std::string buf;
  std::string buf2;
  int num=num_gladiators;
  (void)argument;
          
  if(num==0 && ppl_challenged == 0)
  {
     send_to_char("There is noone in the arena right now.\n", ch);
     return;
  }
  
  send_to_char("&W  Players in the &BRise in Power&W Arena\n", ch);
  send_to_char("-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-", ch);  
  send_to_char("&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-\n", ch);  

  buf = str_printf("Game Length = &R%-3d   &WTime To Start &R%-3d\n", game_length, time_to_start);
  send_to_char(buf, ch);
  buf = str_printf("&WLevel Limits &R%d &Wto &R%d\n", lo_lim, hi_lim);
  send_to_char(buf, ch);
  buf = str_printf("         &WJackpot = &R%d\n",arena_pot);
  send_to_char(buf, ch);
  send_to_char("&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B", ch);
  send_to_char("-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B-&W-&B\n", ch);

  for(g = gladiators; g; g=g->next)
    if (g->ch && g->place == 0) {
      buf2 = str_printf("&W%s\n", g->ch->name);
      send_to_char(buf2,ch);
    }
  return;
}

void do_ahall(CHAR_DATA *ch, char *argument)
{
  std::string site;
//char format[MAX_INPUT_LENGTH], format2[MAX_INPUT_LENGTH];
  struct hall_of_fame_element *fame_node;
      
  std::string buf;
  std::string buf2;

  (void)argument;
          
  if (!fame_list)
  {
     send_to_char("No-one is in the Hall of Fame.\n", ch);
     return;
  }
                                  
     buf2 = "&B|---------------------------------------|\n";
     buf2 += "| &WPast Winners of The Rise in Power Arena&B  |\n";
     buf2 += "|---------------------------------------|\n\n"; 

     send_to_char(buf2, ch);
     buf = str_printf("%-25.25s  %-10.10s  %-16.16s\n",
      "&RName",
      "&RDate",
      "&RAward Amt");
     send_to_char(buf, ch);
     buf = str_printf("%-25.25s  %-10.10s  %-16.16s\n",
        "&B---------------------------------",
        "&B---------------------------------",
        "&B---------------------------------");
 
     send_to_char(buf, ch);
     for (fame_node = fame_list; fame_node; fame_node = fame_node->next)
     {
        struct tm tm_buf;
        char datebuf[32];
        if (fame_node->date &&
            localtime_r(&(fame_node->date), &tm_buf) != NULL &&
            strftime(datebuf, sizeof(datebuf), "%a %b %e", &tm_buf) > 0)
        {
           site = datebuf;
        }
     else
        site = "Unknown";
     buf = str_printf("&W%-25.25s  &R%-10.10s  &Y%-16d\n", fame_node->name, site.c_str(), fame_node->award);
     send_to_char(buf, ch);
     }
     return;
 }

void load_hall_of_fame(GameContext *game)
{
  FILE *fl;
  long date_val = 0;
  int award = 0;
  char name[MAX_INPUT_LENGTH + 1];
  struct hall_of_fame_element *next_node;

  (void)game;

  while (fame_list)
  {
    struct hall_of_fame_element *old_node = fame_list;
    fame_list = fame_list->next;
    DISPOSE(old_node);
  }
  fame_list = NULL;
          
  if (!(fl = fopen(HALL_FAME_FILE, "r")))
  {
    perror("Unable to open hall of fame file");
    return;
  }
  static_assert(MAX_INPUT_LENGTH == 1024, "Update %1024s width in load_hall_of_fame");
  while (fscanf(fl, "%1024s %ld %d", name, &date_val, &award) == 3)
  {
    CREATE(next_node, struct hall_of_fame_element, 1);
    snprintf(next_node->name, sizeof(next_node->name), "%s", name);
    next_node->date = static_cast<time_t>(date_val);
    next_node->award = award;
    next_node->next = fame_list;
    fame_list = next_node;
  }
  
  FCLOSE(fl);
  return;
}
                                                        
void write_fame_list(GameContext *game)
{
  FILE *fl;
  (void)game;
  
  if (!(fl = fopen(HALL_FAME_FILE, "w")))
  {
     bug("Error writing _hall_of_fame_list");
     return;
  }
  write_one_fame_node(fl, fame_list);/* recursively write from end to start */
  FCLOSE(fl);
                    
   return;
}

void write_one_fame_node(FILE * fp, struct hall_of_fame_element * node)
{
  if (node)
  {
    write_one_fame_node(fp, node->next);
    fprintf(fp, "%s %ld %d\n",node->name,(long) node->date, node->award);
  }
}

void find_bet_winners(CHAR_DATA *winner)
{
  DESCRIPTOR_DATA *d;
  CHAR_DATA *wch;
    
  std::string buf1;
      
  std::vector<DESCRIPTOR_DATA *> targets;
  GameContext *ctx = resolve_game_context(winner ? winner->game : nullptr);
  for (d = ctx->first_descriptor; d; d = d->next)
  {
    if (comm_desc_alive(d) && !d->connected)
      targets.push_back(d);
  }

  for (DESCRIPTOR_DATA *td : targets)
  {
    if (!comm_desc_alive(td) || td->connected)
      continue;
    wch = td->original ? td->original : td->character;

    if (wch == NULL)
      continue;
       
    if ((!IS_NPC(wch)) && (GET_BET_AMT(wch) > 0) && (GET_BETTED_ON(wch) == winner))
    {
       const int award = award_arena_credits(wch, GET_BET_AMT(wch) * 2);
       buf1 = str_printf("You have won %d credits on your bet.\n", award);
       send_to_char(buf1, wch);
       GET_BETTED_ON(wch) = NULL;
       GET_BET_AMT(wch) = 0;
    }
  }
}

void do_challenge(CHAR_DATA *ch, char *argument)
{
 CHAR_DATA *victim;
 std::string buf;
   
 if ( ch->challenged != NULL) {
   send_to_char("&WSomeone has challenged YOU already.\n",ch);
   return;
 }
 if ( ( victim = get_char_world( ch, argument ) ) == NULL)
 {
    send_to_char("&WThat character is not of these realms!\n",ch);  
    return;
 }
 
 if (IS_IMMORTAL(ch) || IS_IMMORTAL(victim))
 { 
    send_to_char("Sorry, Immortals are not allowed to participate in the arena.\n",ch);
    return;
 }
      
 if (IS_NPC(victim))
 {
    send_to_char("&WYou cannot challenge mobiles!\n",ch);
    return;
 }
 
 if (victim->name == ch->name)
 {
   send_to_char("&WYou cannot challenge yourself!",ch);
   return;
 }
 
 if (victim->top_level<5)
 {
   send_to_char("&WThat character is too young.\n",ch);
   return;
 }
 
 if ((!(ch->top_level-15<victim->top_level))||(!(ch->top_level+15>victim->top_level)))
 {
   send_to_char("&WThat character is out of your level range.\n",ch);
   return;
 }
 
 if (get_timer(victim,TIMER_PKILLED)>0)
 {
   send_to_char("&WThat player has died within the last 5 minutes and cannot be challenged!\n",ch);
   return;
 }
 
 if ( victim->top_level < 5 )
 {
   send_to_char("You are too young to die.\n",ch);
   return;
 }
 
 if (get_timer(ch,TIMER_PKILLED)>0)
 {
   send_to_char("&WYou have died within the last 5 minutes and cannot challenge anyone.\n",ch);
   return;
 }        
 
 if (num_gladiators>0 || in_start_arena)
 {
    send_to_char("&WSomeone is already in the arena!\n",ch);
    return;
 }
 buf = str_printf("&R%s &Whas challenged you to a duel!\n",ch->name);
 send_to_char(buf,victim);
 send_to_char("&WPlease either accept or decline the challenge.\n\n",victim);
 buf = str_printf("%s has challenged %s to a duel!!\n",ch->name,victim->name);
 to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
 victim->challenged = ch;
}

void do_mchallenge(CHAR_DATA *ch, char *argument)
{
 CHAR_DATA *victim;
 CHAR_DATA *mob;
 std::string buf;
 std::string arg;
 std::string argstr = argument;

 argstr = one_argument( argstr, arg );
 if ( arg.empty() ) {
   send_to_char( "mchallenge <mob> <player>\n", ch );
   return;
 }

 if ( ( mob = get_char_world( ch, arg ) ) == NULL ) {
        send_to_char( "They are not here.\n", ch );
        return;
 }

 if ( ( victim = get_char_world( ch, argstr ) ) == NULL)
 {
    send_to_char("&WThat character is not of these realms!\n",ch);
    return;
 }

 if (!IS_NPC(mob))
 {
    send_to_char("&WYou must mchallenge with mobiles!\n",ch);
    return;
 }

 if (IS_NPC(victim))
 {
    send_to_char("&WYou cannot challenge mobiles!\n",ch);
    return;
 }

 if (victim->name == ch->name)
 {
   send_to_char("&WYou cannot challenge yourself!",ch);
   return;
 }

 if (victim->top_level<5)
 {
   send_to_char("&WThat character is too young.\n",ch);
   return;
 }

 if (get_timer(victim,TIMER_PKILLED)>0)
 {
   send_to_char("&WThat player has died within the last 5 minutes and cannot be challenged!\n",ch);
   return;
 }

 if (num_gladiators>0) {
    send_to_char("&WSomeone is already in the arena!\n",ch);
    return;
 }
 buf = str_printf("&R%s &Whas challenged you to a duel!\n",mob->name);
 send_to_char(buf,victim);
 send_to_char("&WPlease either accept or decline the challenge.\n\n",victim);
 buf = str_printf("%s has challenged %s to a duel!!\n",mob->name,victim->name);
 to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
 victim->challenged = mob;
}


void do_accept(CHAR_DATA *ch, char *argument)
{
  std::string buf;
  struct struct_gladiator *gladiator_node;        
  (void)argument;
  if (!ch || !ch->in_room)
    return;

  if (num_gladiators > 0 || in_start_arena)
  {
   send_to_char("Please wait until the current arena is closed before you accept.\n",ch);
   return;
  }
  
  if (!(ch->challenged))
  {
    send_to_char("You have not been challenged!\n",ch);
    return;
  }
  else
  {            
    CHAR_DATA *dch;
    dch = ch->challenged;

    if (!dch || char_died(dch) || dch == ch || !(dch->in_room) || !(dch->name) || (dch->name[0] == '\0') || !(ch->name) || (ch->name[0] == '\0'))
    {
      ch->challenged = NULL;
      send_to_char("Your challenger is no longer available.\n", ch);
      return;
    }
      
    if ( dch->in_room == ch->in_room )
    {
      send_to_char("You must be in a different room as your challenger.\n",ch);
      return;
    }
    
    buf = str_printf("%s has accepted %ss challenge!\n",ch->name,dch->name);
    to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
    ch->challenged = NULL;
    ch->retran = ch->in_room->vnum;
    char_from_room(ch);
    char_to_room(ch, get_room_index(PREP_END));
    do_look(ch,"auto");
    CREATE(gladiator_node, struct struct_gladiator, 1);
    gladiator_node->game = ch->game;
    gladiator_node->ch = ch;
    gladiator_node->prev_hit = ch->hit;
    gladiator_node->prev_move = ch->move;
    gladiator_node->prev_mana = ch->mana;
    gladiator_node->place = 0;                  //0 means still in it
    gladiator_node->next = gladiators;
    gladiators = gladiator_node;
    dch->retran = dch->in_room->vnum;
    char_from_room(dch);
    char_to_room(dch, get_room_index(PREP_START));
    do_look(dch,"auto");
    CREATE(gladiator_node, struct struct_gladiator, 1);
    gladiator_node->game = ch->game;
    gladiator_node->ch = dch;
    gladiator_node->prev_hit = dch->hit;
    gladiator_node->prev_move = dch->move;
    gladiator_node->prev_mana = dch->mana;
    gladiator_node->place = 0;                  //0 means still in it
    gladiator_node->next = gladiators;
    gladiators = gladiator_node; 
    ppl_challenged = 1;
    time_to_start = 3;
    time_left_in_game =0;
    arena_pot =0;
    bet_pot = 0;
    num_gladiators = 2;
    start_arena(ch->game);
    return;
   }
}

void do_decline(CHAR_DATA *ch, char *argument)
{
 std::string buf;
 (void)argument;
 
 if (ch->challenged)
 {
   buf = str_printf("%s has DECLINED %ss challenge! WHAT A WUSS!!!\n",ch->name,ch->challenged->name ? ch->challenged->name : "someone");
   to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
   ch->challenged=NULL;
   return;
 }
 else 
 {
   send_to_char("You have not been challenged!\n",ch);
   return;
 }
}                                                                                                                                                                                                 

/*
 * Reset bets for those that did not win.
 * Added by Ulysses, rewritten by Darrik Vequir.
 */
void reset_bets(GameContext *game)
{
  CHAR_DATA *ch;
  GameContext *ctx = resolve_game_context(game);

  for (ch = ctx->first_char; ch; ch = ch->next )
    {
      if (ch == NULL)
        continue;

      if (!IS_NPC(ch))
      {
        GET_BETTED_ON(ch) = NULL;
        GET_BET_AMT(ch) = 0;
      }
    }
}

/* Remove a player from the arena */
void remove_from_arena(CHAR_DATA *ch) 
{
  struct struct_gladiator *g;
  std::string buf;
  for(g = gladiators;g;g=g->next) {
    if (g->ch == ch && g->place == 0) {
      g->place = num_gladiators;
      const int place = g->place;
      --num_gladiators;
      ch->hit = g->prev_hit;
      ch->mana = g->prev_mana;
      ch->move = g->prev_move;
      ch->challenged = NULL;
      stop_fighting( ch, TRUE );
      char_from_room(ch);
      char_to_room(ch,get_room_index(ch->retran));
      gmcp_evt_char_vitals(ch);
      do_look(ch,"auto");
      if (char_died(ch))
        return;
      act(AT_YELLOW,"$n falls from the sky.", ch, NULL, NULL, TO_ROOM);
      if (char_died(ch))
        return;
      switch (place) {
        case 1: buf = str_printf("%s is out of the fight in 1st place.",ch->name); break;
        case 2: buf = str_printf("%s is out of the fight in 2nd place.",ch->name); break;
        case 3: buf = str_printf("%s is out of the fight in 3rd place.",ch->name); break;
        default:buf = str_printf("%s is out of the fight in %dth place.",ch->name,place);
      }
      to_channel(buf,CHANNEL_ARENA,"&RArena&W",5);
      return;
    }
  }
}

void arena_cleanup_char(CHAR_DATA *ch)
{
  struct struct_gladiator *g;
  struct struct_gladiator *g_prev = NULL;
  struct struct_gladiator *g_next;
  CHAR_DATA *wch;

  if (ch == NULL)
    return;

  for (g = gladiators; g; g = g_next)
  {
    g_next = g->next;
    if (g->ch == ch)
    {
      if (g->place == 0 && num_gladiators > 0)
        num_gladiators--;
      if (g_prev == NULL)
        gladiators = g_next;
      else
        g_prev->next = g_next;
      DISPOSE(g);
    }
    else
    {
      g_prev = g;
    }
  }

  for (wch = resolve_game_context(ch->game)->first_char; wch; wch = wch->next)
  {
    if (wch->challenged == ch)
      wch->challenged = NULL;
    if (GET_BETTED_ON(wch) == ch)
    {
      GET_BETTED_ON(wch) = NULL;
      GET_BET_AMT(wch) = 0;
    }
  }

  ch->challenged = NULL;
  GET_BETTED_ON(ch) = NULL;
  GET_BET_AMT(ch) = 0;
}
