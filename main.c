/* -*- compilation-read-command: nil; compile-command: "make"; -*- */

#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include<assert.h>
#include<math.h>
#include <string.h>
#include<raylib.h>

#define X 600
#define Y 600
#define POS(x, y) ((y)*X + (x))

#define REALLOC_PLUS 100

#define MIN(x, y) ((x) < (y) ? (x) : (y))
#define MAX(x, y) ((x) > (y) ? (x) : (y))
#define ABS(x) ((x) < 0 ? -(x) : (x))

#define MASK_BARIER -1
#define MASK_EMPTY 0
typedef uint Mask_t;

#define FRONT 0
#define BACK 2
#define RIGHT 1
#define LEFT 3
#define WAIT 4
typedef int Dir_t;

typedef struct Cell {
  size_t bot_id;
  Mask_t mask_mark;
  Dir_t dir_mark;
  float work_left;
} Cell_t;

typedef enum BotState {
  EXPLORE = 0,
  BACKTRACK = 1,
  TERMINATE = 2
} BotState_t;

typedef enum BotColor {
  BOT_NOCOLOR,
  BOT_INTEND_FRONT,
  BOT_INTEND_BACK,
  BOT_INTEND_RIGHT,
  BOT_INTEND_LEFT,
  BOT_INTEND_WAIT,
  BOT_NOBOT, // SHOULD'T BE POSSIBLE FOR BOT TO HAVE
} BotColor_t;

typedef struct BotAction {
  BotColor_t color;
  Mask_t mask_mark;
  Dir_t dir_mark;
  Dir_t move;
  BotState_t state;
  Dir_t orientation;
  bool work;
} BotAction_t;

typedef struct Bot {
  bool exists;
  int x;
  int y;
  BotState_t state;
  BotState_t future_state;
  BotColor_t color;
  BotColor_t future_color;
  Dir_t orientation;
  bool working;
  bool future_working;
} Bot_t;

char* botStateStr(BotState_t state) {
  switch(state) {
  case EXPLORE:
    return "EXPLORE";
  case BACKTRACK:
    return "BACKTRACK";
  case TERMINATE:
    return "TERMINATEE";
  }
}

char* botColorStr(BotColor_t color) {
  switch(color) {
  case BOT_NOCOLOR:
    return "NOCOLOR";
  case BOT_INTEND_WAIT:
    return "INTEND_WAIT";
  case BOT_INTEND_FRONT:
    return "INTEND_FRONT";
  case BOT_INTEND_BACK:
    return "INTEND_BACK";
  case BOT_INTEND_RIGHT:
    return "INTEND_RIGHT";
  case BOT_INTEND_LEFT:
    return "INTEND_LEFT";
  case BOT_NOBOT:
    return "NOBOT";
  }
}

Dir_t dirReverse(Dir_t dir) {
  switch(dir) {
  case WAIT:
    return WAIT;
  case FRONT:
    return BACK;
  case BACK:
    return FRONT;
  case RIGHT:
    return LEFT;
  case LEFT:
    return RIGHT;
  }
}

char* dirStr(Dir_t dir) {
  switch(dir) {
  case WAIT:
    return "WAIT";
  case FRONT:
    return "FRONT";
  case BACK:
    return "BACK";
  case RIGHT:
    return "RIGHT";
  case LEFT:
    return "LEFT";
  }
}

Color GetRainbowColor(Mask_t mask)
{
  float hue = (mask * 137.507764f);
  float sat = 0.9f;
  float val = 0.5f + 0.5f * ((mask & 16) ? 1.0f : 0.6f);

  return ColorFromHSV(hue, sat, val);
}

bool movementColorP(BotColor_t color) {
  return color == BOT_INTEND_FRONT || color == BOT_INTEND_BACK || color == BOT_INTEND_RIGHT || color == BOT_INTEND_LEFT;
}

Dir_t colorDirValue(BotColor_t color) {
  switch(color) {
  case BOT_INTEND_FRONT:
    return FRONT;
  case BOT_INTEND_BACK:
    return BACK;
  case BOT_INTEND_RIGHT:
    return RIGHT;
  case BOT_INTEND_LEFT:
    return LEFT;
  case BOT_INTEND_WAIT:
  default:
    return WAIT;
  }
}

BotColor_t dirColorValue(Dir_t dir) {
  switch(dir) {
  case FRONT:
    return BOT_INTEND_FRONT;
  case BACK:
    return BOT_INTEND_BACK;
  case RIGHT:
    return BOT_INTEND_RIGHT;
  case LEFT:
    return BOT_INTEND_LEFT;
  case WAIT:
    return BOT_INTEND_WAIT;
  }
}

BotAction_t botAct(BotColor_t self_color,
		   BotColor_t front_color,
		   BotColor_t far_front_color,
		   BotColor_t back_color,
		   BotColor_t far_back_color,
		   BotColor_t right_color,
		   BotColor_t far_right_color,
		   BotColor_t left_color,
		   BotColor_t far_left_color,
		   BotColor_t front_right_color,
		   BotColor_t front_left_color,
		   BotColor_t back_right_color,
		   BotColor_t back_left_color,
		   Mask_t current_mask,
		   Mask_t front_mask,
		   Mask_t back_mask,
		   Mask_t right_mask,
		   Mask_t left_mask,
		   Dir_t current_dir,
		   Dir_t front_dir,
		   Dir_t back_dir,
		   Dir_t right_dir,
		   Dir_t left_dir,
		   BotState_t self_state,
		   BotState_t front_state,
		   BotState_t back_state,
		   BotState_t right_state,
		   BotState_t left_state,
		   Dir_t orientation,
		   bool working,
		   bool work_left,
		   int x,
		   int y,
		   int id,
		   uint phase,
		   uint srreg) {
  Mask_t masks[4];
  masks[0] = front_mask;
  masks[1] = right_mask;
  masks[2] = back_mask;
  masks[3] = left_mask;

  Dir_t dirs[4];
  dirs[0] = front_dir;
  dirs[1] = right_dir;
  dirs[2] = back_dir;
  dirs[3] = left_dir;

  BotState_t states[4];
  states[0] = front_state;
  states[1] = right_state;
  states[2] = back_state;
  states[3] = left_state;

  BotColor_t colors[4];
  colors[0] = front_color;
  colors[1] = right_color;
  colors[2] = back_color;
  colors[3] = left_color;
  
  BotAction_t ret;
  ret.color = self_color;
  ret.dir_mark = current_dir;
  ret.mask_mark = current_mask;
  ret.move = WAIT;
  ret.orientation = orientation;
  ret.work = false;
  ret.state = self_state;

  if(self_state == TERMINATE) {
    return ret;
  }  

  //printf("CURRENT MASK %i\n", current_mask);
  ret.mask_mark = current_mask | 1;
  if(current_mask == MASK_EMPTY) {
    //printf("YAHOO %s\n", botColorStr(self_color));
    ret.dir_mark = colorDirValue(self_color);
  }

  // printf("back %s %s\n", botColorStr(back_color), botColorStr(dirColorValue(dirReverse(BACK))));
  for(Dir_t offset = 0; offset < 4; offset++) {
    if(colors[offset] == dirColorValue(dirReverse(offset))) {
      work_left = false;
    }
  }
  
  // This must be done after marking
  if(work_left) {
    ret.work = true;
    ret.color = BOT_INTEND_WAIT;
    return ret;
  }

  /* printf("self: %s front: %s back: %s right: %s left: %s\n", */
  /* 	 botColorStr(self_color), */
  /* 	 botColorStr(front_color), */
  /* 	 botColorStr(back_color), */
  /* 	 botColorStr(right_color), */
  /* 	 botColorStr(left_color)); */

  /* printf("self: %i front: %i back: %i right: %i left: %i\n", */
  /* 	 current_mask, */
  /* 	 front_mask, */
  /* 	 back_mask, */
  /* 	 right_mask, */
  /* 	 left_mask); */

  if(phase == 0) {
    //printf("NIGGER\n");
    switch(self_state) {
    case EXPLORE:
      //printf("EXPLORE\n");
      for(Dir_t offset = 0; offset < 4; offset++) {
	Dir_t val = (offset) % 4;
        if (masks[val] == MASK_EMPTY) {
          ret.color = dirColorValue(val);
          ret.orientation = val;
          return ret;
        }
      }

      // Not Exausted But Already Taken
      for(Dir_t offset = 0; offset < 4; offset++) {
	Dir_t val = (offset) % 4;
	if((masks[val] & 3) == 1 && dirs[val] == val) {
	  ret.color = dirColorValue(val);
	  ret.orientation = val;
	  if(states[val] != BACKTRACK) {
	    return ret;
	  }
	}
      }
      
      ret.color = BOT_INTEND_WAIT;
      ret.state = BACKTRACK;
      
      break;

    case BACKTRACK:
      //printf("BACKTRACK\n");
      for(Dir_t offset = -1; offset < 3; offset++) {
	//Dir_t val = (4 + orientation + offset) % 4;
	Dir_t val = (4 + offset) % 4;
	if(masks[val] == MASK_EMPTY) {
	  ret.color = dirColorValue(val);
	  ret.orientation = val;
	  ret.state = EXPLORE;
	  return ret;
	}
      }

      // Not Exausted But Already Taken
      for(Dir_t offset = -1; offset < 3; offset++) {
	Dir_t val = (4 + orientation + offset) % 4;
	if((masks[val] & 3) == 1 && dirs[val] == val) {
	  ret.color = dirColorValue(val);
	  ret.orientation = val;
	  return ret;
	}
      }

      ret.mask_mark = current_mask | 2;

      //printf("DIR: %s\n", dirStr(ret.dir_mark));
      ret.color = dirColorValue(dirReverse(ret.dir_mark));
      ret.orientation = dirReverse(ret.dir_mark);

      if(ret.dir_mark == WAIT) {
	ret.state = TERMINATE;
      } else {

	// printf("%i\n", states[dirReverse(ret.dir_mark)]);
	// printf("YAHOO: %s\n", botStateStr(states[dirReverse(ret.dir_mark)]));
	if (states[dirReverse(ret.dir_mark)] == TERMINATE) {
	  ret.state = TERMINATE;
	}
      }

      break;

    case TERMINATE:
      break;
    }
    
  } else {
    // printf("NAGGER\n");
    // Priority: FRONT RIGHT BACK LEFT
    // ret.color = BOT_NOCOLOR;
    switch(self_color) {
    case BOT_INTEND_FRONT:
      //   1
      //   |
      //   V
      //4  D  2
      //
      //
      //   3
      if(front_color == BOT_NOBOT) {
	ret.move = FRONT;
	ret.color = BOT_INTEND_FRONT;
      }
      break;
    case BOT_INTEND_RIGHT:
      //   1
      //   
      //   
      //4  D<-2
      //
      //
      //   3
      if(right_color == BOT_NOBOT) {
	if(back_right_color != BOT_INTEND_FRONT) {
	  ret.move = RIGHT;
	  ret.color = BOT_INTEND_RIGHT;
	}
      }
      break;
    case BOT_INTEND_BACK:
      //   1
      //   
      //   
      //4  D  2
      //   ^
      //   |
      //   3
      if(back_color == BOT_NOBOT) {
	if(far_back_color != BOT_INTEND_FRONT &&
	   back_left_color != BOT_INTEND_RIGHT) {
	  ret.move = BACK;
	  ret.color = BOT_INTEND_BACK;
	}
      }
      break;
    case BOT_INTEND_LEFT:
      //   1
      //   
      //   
      //4->D  2
      //
      //
      //   3
      if(left_color == BOT_NOBOT) {
	if(back_left_color != BOT_INTEND_FRONT &&
	   far_left_color != BOT_INTEND_RIGHT &&
	   front_left_color != BOT_INTEND_BACK) {
	  ret.move = LEFT;
	  ret.color = BOT_INTEND_LEFT;
	}
      }
      break;
    case BOT_INTEND_WAIT:
    default:
      break;
    }
  }

  return ret;
}

static Cell_t map[X*Y];
static Cell_t other_map[X*Y];

static Bot_t* bots;
static size_t bots_size = 0;
static size_t bots_asize = 0;

size_t addBot(Bot_t bot) {
  assert(bot.color != BOT_NOBOT);
  assert(map[POS(bot.x, bot.y)].bot_id == -1);
  if(bots_size == bots_asize) {
    Bot_t* new_bots = realloc(bots, sizeof(Bot_t)*(bots_asize + REALLOC_PLUS));
    if(new_bots == 0) {
      // mem alloc failure 
      return -1;
    }

    for(size_t i = bots_asize + 1; i < bots_size + REALLOC_PLUS; i++) {
      new_bots[i].exists = false;
    }
    
    bots = new_bots;
    bots_asize = bots_asize + REALLOC_PLUS;
    bots[bots_size] = bot;
    bots[bots_size].exists = true;
    
    map[POS(bot.x, bot.y)].bot_id = bots_size;
    other_map[POS(bot.x, bot.y)].bot_id = bots_size;

    bots_size += 1;
    return bots_size - 1;
  }
  for(size_t i = 0; i < bots_asize; i++) {
    if(!bots[i].exists) {
      bots[i] = bot;
      bots[i].exists = true;
      bots_size += 1;

      map[POS(bot.x, bot.y)].bot_id = i;
      other_map[POS(bot.x, bot.y)].bot_id = i;

      return i;
    }
  }

  // Impossible code path
  assert(false);
}

bool removeBot(size_t id) {
  if(bots[id].exists) {
    bots[id].exists = false;
    bots_size = bots_size - 1;
    
    assert(map[POS(bots[id].x, bots[id].y)].bot_id == id);
    map[POS(bots[id].x, bots[id].y)].bot_id = -1;
    other_map[POS(bots[id].x, bots[id].y)].bot_id = -1;
    return true;
  }

  return false;
}

BotColor_t cellBotColor(Cell_t cell) {
  if(cell.bot_id == -1) {
    return BOT_NOBOT;
  }
  assert(bots[cell.bot_id].exists);
  return bots[cell.bot_id].color;
}

void removePathExaustion(int x, int y) {
  while(map[POS(x, y)].dir_mark != WAIT) {
    map[POS(x, y)].mask_mark = map[POS(x, y)].mask_mark & 1;
    other_map[POS(x, y)].mask_mark = other_map[POS(x, y)].mask_mark & 1;
    switch(dirReverse(map[POS(x, y)].dir_mark)) {
    case WAIT:
      assert(false);
    case FRONT:
      y += 1;
      break;
    case BACK:
      y -= 1;
      break;
    case RIGHT:
      x += 1;
      break;
    case LEFT:
      x -= 1;
      break;
    }
  }
}

void removeWall(int x, int y) {
  map[POS(x, y)].mask_mark = MASK_EMPTY;
  other_map[POS(x, y)].mask_mark = MASK_EMPTY;
  for(int dx = -1; dx < 2; dx++) {
    for(int dy = -1; dy < 2; dy++) {
      if(0 <= x + dx && x + dx < X && 0 <= y + dy && y + dy < Y) {
	removePathExaustion(x + dx, y + dy);
      } 
    }
  }
}

typedef enum DisplayMode {
  MaskMode,
  DirMode,
  ColorsMode,
  WorkLeftMode,
  BotMode
} DisplayMode_t;

static DisplayMode_t display_mode = DirMode;

int main(void) {
  // Logic Setup 
  for(int x = 0; x < X; x++) {
    for(int y = 0; y < Y; y++) {
      map[POS(x, y)].bot_id = -1;
      map[POS(x, y)].mask_mark = MASK_EMPTY;
      map[POS(x, y)].dir_mark = WAIT;
      map[POS(x, y)].work_left = 1;

      other_map[POS(x, y)].bot_id = -1;
      other_map[POS(x, y)].mask_mark = MASK_EMPTY;
      other_map[POS(x, y)].dir_mark = WAIT;
      other_map[POS(x, y)].work_left = 1;

      
      if((x % 11 == 6 || x % 11 == 5 || x % 11 == 7) &&
	 (y % 11 == 6 || y % 11 == 5 || y % 11 == 7)) {
	map[POS(x, y)].mask_mark = MASK_BARIER;
	other_map[POS(x, y)].mask_mark = MASK_BARIER;
      }
    }
  }

  for(int x = X/3; x < X*2/3; x++) {
    for(int y = Y/3; y < Y*2/3; y++) {
      if (x == X/3 || x == X*2/3 - 1 || y == Y/3 || y == Y*2/3 - 1) {
        map[POS(x, y)].mask_mark = MASK_BARIER;
        other_map[POS(x, y)].mask_mark = MASK_BARIER;
      }
    }
  }

  /* map[POS(X/2, Y/3)].mask_mark = MASK_EMPTY; */
  /* other_map[POS(X/2, Y/3)].mask_mark = MASK_EMPTY; */
  
  Bot_t default_bot;
  default_bot.exists = true;
  default_bot.x = 0;
  default_bot.y = 0;
  default_bot.state = EXPLORE;
  default_bot.color = BOT_NOCOLOR;
  default_bot.orientation = RIGHT;
  default_bot.working = false;
  addBot(default_bot);
  
  // Graphic Setup
  const int texture_width = 800;
  const int texture_height = 800;
  
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(texture_width, texture_height, "Mining Automata Simulator 2");

  RenderTexture2D render_texture = LoadRenderTexture(X, Y);
  Color cpuTexture[X*Y];
  
  Rectangle src_rect = {0, 0, (float)X, (float)Y};
  Rectangle dst_rect = {-(float)texture_width/2, -(float)texture_height/2, (float)texture_width, (float)texture_height};

  Vector2 origin = {0, 0};

  bool IsKeyDown_KEY_N_PREVIOUS = false;
  bool IsKeyDown_KEY_P_PREVIOUS = false;
  bool IsKeyDown_KEY_COMMA_PREVIOUS = false;
  bool IsKeyDown_KEY_PERIOD_PREVIOUS = false;
  bool IsKeyDown_KEY_C_PREVIOUS = false;
  bool IsKeyDown_KEY_T_PREVIOUS = false;
  bool pause = true;
  bool bots_transparent = false;
  bool terminated_printed = false;
  
  SetTargetFPS(60);

  uint phase = 0;
  uint total_logic_cycles = 0;
  uint terminated = 0;
  uint srreg = 2137;
  
  float logic_time_elapsed = 0;
  float logic_per_second = 100;
  float zoom = 1;

  int screen_width = GetScreenWidth();
  int screen_height = GetScreenHeight();
   
  while (!WindowShouldClose()) {
    float delta = GetFrameTime();
    logic_time_elapsed += delta;

    if(IsWindowResized()) {
      int new_screen_width = GetScreenWidth();
      int new_screen_height = GetScreenHeight();
      
      //origin.x += (screen_width - new_screen_width)/2;
      //origin.y += (screen_height - new_screen_height)/2;

      screen_width = new_screen_width;
      screen_height = new_screen_height;
    }
   
    // Input 
    if(IsKeyDown(KEY_W)) {origin.y -= texture_height*delta;}
    if(IsKeyDown(KEY_S)) {origin.y += texture_height*delta;}
    if(IsKeyDown(KEY_A)) {origin.x -= texture_width*delta;}
    if(IsKeyDown(KEY_D)) {origin.x += texture_width*delta;}
    
    if(IsKeyDown(KEY_EQUAL)) {
      zoom *= powf(2, delta);
      origin.x *= powf(2, delta);
      origin.y *= powf(2, delta);
      dst_rect.x *= powf(2, delta);
      dst_rect.y *= powf(2, delta);
      dst_rect.width *= powf(2, delta);
      dst_rect.height *= powf(2, delta);
    }
    
    if(IsKeyDown(KEY_MINUS)) {
      zoom *= powf(2, -delta);
      origin.x *= powf(2, -delta);
      origin.y *= powf(2, -delta);
      dst_rect.x *= powf(2, -delta);
      dst_rect.y *= powf(2, -delta);
      dst_rect.width *= powf(2, -delta);
      dst_rect.height *= powf(2, -delta);
    }

    if(IsKeyDown(KEY_ONE))     {display_mode = MaskMode;}
    if(IsKeyDown(KEY_TWO))     {display_mode = DirMode;}
    if(IsKeyDown(KEY_THREE))   {display_mode = ColorsMode;}
    if(IsKeyDown(KEY_FOUR))    {display_mode = WorkLeftMode;}
    if(IsKeyDown(KEY_FIVE))    {display_mode = BotMode;}

    if(IsKeyDown(KEY_R)) {
      removeWall(X/2, Y/3);
      for(size_t id = 0; id < bots_asize; id++) {
	if(bots[id].exists) {
	  bots[id].state = EXPLORE;
	}
      }
    }
    
    if(IsKeyDown(KEY_P) && !IsKeyDown_KEY_P_PREVIOUS) {
      logic_time_elapsed = 1/logic_per_second;
      pause = !pause;
    }

    int do_logic = 0;

    if(IsKeyDown(KEY_N) && !IsKeyDown_KEY_N_PREVIOUS) {
      do_logic = 1;
    }

    if(!pause) {
      do_logic = floorf(logic_time_elapsed*logic_per_second);
    }
    
    if(IsKeyDown(KEY_COMMA) && !IsKeyDown_KEY_COMMA_PREVIOUS) {
      float current_minus = powf(10, floorf(log10f(logic_per_second)));
      while(current_minus >= 1) {
        if (logic_per_second > current_minus) {
          logic_per_second -= current_minus;
          break;
        }
	current_minus /= 10;
      }
    }

    if(IsKeyDown(KEY_PERIOD) && !IsKeyDown_KEY_PERIOD_PREVIOUS) {
      logic_per_second += powf(10, floorf(log10f(logic_per_second)));
    }

    if(IsKeyDown(KEY_C) && !IsKeyDown_KEY_C_PREVIOUS) { 
      if(map[POS(default_bot.x, default_bot.y)].bot_id == -1) {
	addBot(default_bot);
      }
    }

    if(IsKeyDown(KEY_T) && !IsKeyDown_KEY_T_PREVIOUS) {
      bots_transparent = !bots_transparent;
    }

    IsKeyDown_KEY_N_PREVIOUS = IsKeyDown(KEY_N);
    IsKeyDown_KEY_P_PREVIOUS = IsKeyDown(KEY_P);
    IsKeyDown_KEY_COMMA_PREVIOUS = IsKeyDown(KEY_COMMA);
    IsKeyDown_KEY_PERIOD_PREVIOUS = IsKeyDown(KEY_PERIOD);
    IsKeyDown_KEY_C_PREVIOUS = IsKeyDown(KEY_C);
    IsKeyDown_KEY_T_PREVIOUS = IsKeyDown(KEY_T);

    // Logic
    for(int logic_i = 0; logic_i < do_logic; logic_i++) {
      /* if(map[POS(default_bot.x, default_bot.y)].bot_id == -1) { */
      /* 	addBot(default_bot); */
      /* } */
      
      for(size_t id = 0; id < bots_asize; id++) {
	if(bots[id].exists) {
	  BotColor_t front_color;
	  BotColor_t far_front_color;
	  BotColor_t back_color;
	  BotColor_t far_back_color;
	  BotColor_t right_color;
	  BotColor_t far_right_color;
	  BotColor_t left_color;
	  BotColor_t far_left_color;
	  BotColor_t front_right_color;
	  BotColor_t front_left_color;
	  BotColor_t back_right_color;
	  BotColor_t back_left_color;
	  Mask_t front_mask;
	  Mask_t back_mask;
	  Mask_t right_mask;
	  Mask_t left_mask;
	  Dir_t front_dir;
	  Dir_t back_dir;
	  Dir_t right_dir;
	  Dir_t left_dir;
	  BotState_t front_state;
	  BotState_t back_state;
	  BotState_t right_state;
	  BotState_t left_state;
	  
	  // printf("x: %i y: %i\n", bots[id].x, bots[id].y);
	  
	  // SENSE CARDINAL CLOSE
          if(bots[id].x > 0) {
	    left_mask = map[POS(bots[id].x - 1, bots[id].y)].mask_mark;
	    left_dir = map[POS(bots[id].x - 1, bots[id].y)].dir_mark;
	    left_state = map[POS(bots[id].x - 1, bots[id].y)].bot_id == -1 ? BACKTRACK : bots[map[POS(bots[id].x - 1, bots[id].y)].bot_id].state;
	    left_color = cellBotColor(map[POS(bots[id].x - 1, bots[id].y)]);
	  } else {
	    left_mask = MASK_BARIER;
	    left_dir = WAIT;
	    left_state = TERMINATE;
	    left_color = BOT_NOBOT;
	  }

	  if(bots[id].x < X - 1) {
	    right_mask = map[POS(bots[id].x + 1, bots[id].y)].mask_mark;
	    right_dir = map[POS(bots[id].x + 1, bots[id].y)].dir_mark;
	    right_state = map[POS(bots[id].x + 1, bots[id].y)].bot_id == -1 ? BACKTRACK : bots[map[POS(bots[id].x + 1, bots[id].y)].bot_id].state;
	    right_color = cellBotColor(map[POS(bots[id].x + 1, bots[id].y)]);
	  } else {
	    right_mask = MASK_BARIER;
	    right_dir = WAIT;
	    right_state = TERMINATE;
	    right_color = BOT_NOBOT;
	  }
	  
          if (bots[id].y < Y - 1) {
            front_mask = map[POS(bots[id].x, bots[id].y + 1)].mask_mark;
	    front_dir = map[POS(bots[id].x, bots[id].y + 1)].dir_mark;
	    front_state = map[POS(bots[id].x, bots[id].y + 1)].bot_id == -1 ? BACKTRACK : bots[map[POS(bots[id].x, bots[id].y + 1)].bot_id].state;
            front_color = cellBotColor(map[POS(bots[id].x, bots[id].y + 1)]);
          } else {
	    front_mask = MASK_BARIER;
	    front_dir = WAIT;
	    front_state = TERMINATE;
	    front_color = BOT_NOBOT;
          }

	  if(bots[id].y > 0) {
            back_mask = map[POS(bots[id].x, bots[id].y - 1)].mask_mark;
	    back_dir = map[POS(bots[id].x, bots[id].y - 1)].dir_mark;
	    back_state = map[POS(bots[id].x, bots[id].y - 1)].bot_id == -1 ? BACKTRACK : bots[map[POS(bots[id].x, bots[id].y - 1)].bot_id].state;
	    back_color = cellBotColor(map[POS(bots[id].x, bots[id].y - 1)]);
	  } else {
	    back_mask = MASK_BARIER;
	    back_dir = WAIT;
	    back_state = TERMINATE;
	    back_color = BOT_NOBOT;
	  }

          // SENSE CARDINAL FAR
	  if(bots[id].x > 1) {
	    far_left_color = cellBotColor(map[POS(bots[id].x - 2, bots[id].y)]);
	  } else {
	    far_left_color = BOT_NOBOT;
	  }

	  if(bots[id].x < X - 2) {
	    far_right_color = cellBotColor(map[POS(bots[id].x + 2, bots[id].y)]);
	  } else {
	    far_right_color = BOT_NOBOT;
	  }
	  
          if (bots[id].y < Y - 2) {
            far_front_color = cellBotColor(map[POS(bots[id].x, bots[id].y + 2)]);
          } else {
	    far_front_color = BOT_NOBOT;
          }

	  if(bots[id].y > 1) {
	    far_back_color = cellBotColor(map[POS(bots[id].x, bots[id].y - 2)]);
	  } else {
	    far_back_color = BOT_NOBOT;
	  }
	  
	  // SENSE DIAGONAL 
          if (bots[id].x > 0 && bots[id].y > 0) {
	    back_left_color = cellBotColor(map[POS(bots[id].x - 1, bots[id].y - 1)]);
          } else {
	    back_left_color = BOT_NOBOT;
          }

	  if (bots[id].x < X - 1 && bots[id].y > 0) {
	    back_right_color = cellBotColor(map[POS(bots[id].x + 1, bots[id].y - 1)]);
          } else {
	    back_right_color = BOT_NOBOT;
          }

	  if (bots[id].x > 0 && bots[id].y < Y - 1) {
	    front_left_color = cellBotColor(map[POS(bots[id].x - 1, bots[id].y + 1)]);
          } else {
	    front_left_color = BOT_NOBOT;
          }

	  if (bots[id].x < Y - 1 && bots[id].y < Y - 1) {
	    front_right_color = cellBotColor(map[POS(bots[id].x + 1, bots[id].y + 1)]);
          } else {
	    front_right_color = BOT_NOBOT;
          }

	  // WORK
	  if(bots[id].working) {
	    other_map[POS(bots[id].x, bots[id].y)].work_left -= 0.1;
	    if (other_map[POS(bots[id].x, bots[id].y)].work_left <= 0) {
	      other_map[POS(bots[id].x, bots[id].y)].work_left = 0;
	    }
          }

          // Apply Action
          BotAction_t action = botAct(bots[id].color,
				      front_color,
				      far_front_color,
				      back_color,
				      far_back_color,
				      right_color,
				      far_right_color,
				      left_color,
				      far_left_color,
				      front_right_color,
				      front_left_color,
				      back_right_color,
				      back_left_color,
				      map[POS(bots[id].x, bots[id].y)].mask_mark,
				      front_mask,
				      back_mask,
				      right_mask,
				      left_mask,
				      map[POS(bots[id].x, bots[id].y)].dir_mark,
				      front_dir,
				      back_dir,
				      right_dir,
				      left_dir,
				      bots[id].state,
				      front_state,
				      back_state,
				      right_state,
				      left_state,
				      bots[id].orientation,
				      bots[id].working,
				      map[POS(bots[id].x, bots[id].y)].work_left > 0,
				      bots[id].x,
				      bots[id].y,
				      id,
				      phase,
				      srreg);


	  // Cant be terminated and do anything
	  assert(bots[id].state != TERMINATE || action.move == WAIT);
	  assert(bots[id].state != TERMINATE || action.orientation == bots[id].orientation);
	  assert(bots[id].state != TERMINATE || action.state == TERMINATE);
	  assert(bots[id].state != TERMINATE || action.color == bots[id].color);
	  assert(bots[id].state != TERMINATE || action.mask_mark == map[POS(bots[id].x, bots[id].y)].mask_mark);
	  assert(bots[id].state != TERMINATE || action.dir_mark == map[POS(bots[id].x, bots[id].y)].dir_mark);
	  assert(bots[id].state != TERMINATE || !action.work);
	  bots[id].future_state = action.state;
	  if(action.state == TERMINATE && bots[id].state != TERMINATE) {
	    terminated += 1;
	  }

	  bots[id].orientation = action.orientation;
	  
	  // Cant switch to imposible color
	  assert(action.color != BOT_NOBOT);
	  bots[id].future_color = action.color;
	  
	  // Cant work and move
	  assert(!action.work || action.move == WAIT);
	  bots[id].future_working = action.work;
	  
	  other_map[POS(bots[id].x, bots[id].y)].mask_mark = action.mask_mark;
	  other_map[POS(bots[id].x, bots[id].y)].dir_mark = action.dir_mark;
	 
	  switch(action.move) {
	  case WAIT:
	    break;
	  case FRONT:
	    assert(bots[id].y != Y - 1);
	    other_map[POS(bots[id].x, bots[id].y)].bot_id = -1;
	    bots[id].y = bots[id].y + 1;
	    assert(map[POS(bots[id].x, bots[id].y)].bot_id == -1);
	    assert(other_map[POS(bots[id].x, bots[id].y)].bot_id == -1);
	    other_map[POS(bots[id].x, bots[id].y)].bot_id = id;
	    break;
	  case BACK:
	    assert(bots[id].y != 0);
	    other_map[POS(bots[id].x, bots[id].y)].bot_id = -1;
	    bots[id].y = bots[id].y - 1;
	    assert(map[POS(bots[id].x, bots[id].y)].bot_id == -1);
	    assert(other_map[POS(bots[id].x, bots[id].y)].bot_id == -1);
	    other_map[POS(bots[id].x, bots[id].y)].bot_id = id;
	    break;
	  case RIGHT:
	    assert(bots[id].x != X - 1);
	    other_map[POS(bots[id].x, bots[id].y)].bot_id = -1;
	    bots[id].x = bots[id].x + 1;
	    assert(map[POS(bots[id].x, bots[id].y)].bot_id == -1);
	    assert(other_map[POS(bots[id].x, bots[id].y)].bot_id == -1);
	    other_map[POS(bots[id].x, bots[id].y)].bot_id = id;
	    break;
	  case LEFT:
	    assert(bots[id].x != 0);
	    other_map[POS(bots[id].x, bots[id].y)].bot_id = -1;
	    bots[id].x = bots[id].x - 1;
	    assert(map[POS(bots[id].x, bots[id].y)].bot_id == -1);
	    assert(other_map[POS(bots[id].x, bots[id].y)].bot_id == -1);
	    other_map[POS(bots[id].x, bots[id].y)].bot_id = id;
	    break;
	  }
	}
      }

      // Update bot status
      for(size_t id = 0; id < bots_asize; id++) {
        if (bots[id].exists) {
	  bots[id].color = bots[id].future_color;
	  bots[id].state = bots[id].future_state;
	  bots[id].working = bots[id].future_working;
	}
      }

      // Swap maps in order to simulate synchronicity
      memcpy(map, other_map, X * Y * sizeof(Cell_t)); 
      
      if(terminated == bots_size && !terminated_printed) {
	terminated_printed = true;
	printf("TOTAL: %i\n", total_logic_cycles);
      } else {
	total_logic_cycles += 1;
      }
      
      phase = (phase + 1) % 2;
      uint bit = (srreg ^ (srreg >> 1) ^ (srreg >> 3) ^ (srreg >> 12)) & 1;
      srreg = (srreg >> 1) | (bit << 15);
    }

    logic_time_elapsed -= do_logic/logic_per_second;
    
    // Graphics
    switch(display_mode) {
    case MaskMode:
      for(int x = 0; x < X; x++) {
	for (int y = 0; y < Y; y++) {
	  if(map[POS(x, y)].bot_id != -1 && !bots_transparent) {
	    cpuTexture[POS(x, y)] = WHITE;
	  } else {
            switch (map[POS(x, y)].mask_mark) {
            case MASK_BARIER:
              cpuTexture[POS(x, y)] = GRAY;
              break;
            case MASK_EMPTY:
              cpuTexture[POS(x, y)] = BLACK;
              break;
            default:
              cpuTexture[POS(x, y)] = GetRainbowColor(map[POS(x, y)].mask_mark);
              break;
            }
          }
        }
      }
      break;
    case DirMode:
      for(int x = 0; x < X; x++) {
	for (int y = 0; y < Y; y++) {
	  if(map[POS(x, y)].mask_mark == MASK_BARIER) {
	    cpuTexture[POS(x, y)] = GRAY;
	  } else if(map[POS(x, y)].bot_id != -1 && !bots_transparent) {
	    cpuTexture[POS(x, y)] = WHITE;
	  } else {
            switch (map[POS(x, y)].dir_mark) {
            case WAIT:
              cpuTexture[POS(x, y)] = BLACK;
              break;
            case FRONT:
              cpuTexture[POS(x, y)] = PINK;
              break;
            case BACK:
              cpuTexture[POS(x, y)] = ORANGE;
              break;
            case RIGHT:
              cpuTexture[POS(x, y)] = BLUE;
              break;
            case LEFT:
              cpuTexture[POS(x, y)] = YELLOW;
              break;
            }
          }
        }
      }
      break;
    case ColorsMode:
      for(int x = 0; x < X; x++) {
	for (int y = 0; y < Y; y++) {
	  if(map[POS(x, y)].bot_id == -1) {
            if (map[POS(x, y)].mask_mark == MASK_BARIER) {
              cpuTexture[POS(x, y)] = GRAY;
            } else {
              cpuTexture[POS(x, y)] = BLACK;
            }
          } else {
	    switch(bots[map[POS(x, y)].bot_id].color) {
	    case BOT_NOCOLOR:
	      cpuTexture[POS(x, y)] = WHITE;
	      break;
	    case BOT_INTEND_FRONT:
	      cpuTexture[POS(x, y)] = PINK;
	      break;
	    case BOT_INTEND_BACK:
	      cpuTexture[POS(x, y)] = ORANGE;
	      break;
	    case BOT_INTEND_RIGHT:
	      cpuTexture[POS(x, y)] = BLUE;
	      break;
	    case BOT_INTEND_LEFT:
	      cpuTexture[POS(x, y)] = YELLOW;
	      break;
	    case BOT_INTEND_WAIT:
	      cpuTexture[POS(x, y)] = RED;
	      break;
	    case BOT_NOBOT:
	      assert(false);
	      break;
	    }
          }
        }
      }
      break;
    case WorkLeftMode:
      for(int x = 0; x < X; x++) {
	for(int y = 0; y < Y; y++) {
          if (map[POS(x, y)].mask_mark == MASK_BARIER) {
	    cpuTexture[POS(x, y)] = GRAY;
          } else {
            cpuTexture[POS(x, y)].r = 255 * map[POS(x, y)].work_left;
            cpuTexture[POS(x, y)].g = 255 * (1 - map[POS(x, y)].work_left);
            cpuTexture[POS(x, y)].b = 0;
            cpuTexture[POS(x, y)].a = 255;
          } 
        }
      }
      break;
    case BotMode:
      for(int x = 0; x < X; x++) {
	for(int y = 0; y < Y; y++) {
	  if(map[POS(x, y)].bot_id == -1) {
	    if(map[POS(x, y)].mask_mark == MASK_BARIER) {
              cpuTexture[POS(x, y)] = GRAY;
            } else {
              cpuTexture[POS(x, y)] = BLACK;
            }
          } else {
	    switch(bots[map[POS(x,y)].bot_id].state) {
	    case EXPLORE:
	      cpuTexture[POS(x, y)] = GREEN;
	      break;
	    case BACKTRACK:
	      cpuTexture[POS(x, y)] = BLUE;
	      break;
	    case TERMINATE:
	      cpuTexture[POS(x, y)] = RED;
	    }
	  }
	  
	}
      }
      break;
    }

    UpdateTexture(render_texture.texture, cpuTexture);
    
    BeginDrawing();
    ClearBackground(GRAY);

    origin.x += -texture_width/2;
    origin.y += -texture_height/2;

    DrawTexturePro(render_texture.texture, src_rect, dst_rect, origin, 0.0f, WHITE);
    DrawFPS(0, 0);
    
    origin.x -= -texture_width/2;
    origin.y -= -texture_height/2;
    
    char* mode_text;
    switch(display_mode) {
    case MaskMode:
      mode_text = "Mask Mode";
      break;
    case DirMode:
      mode_text = "Dir Mode";
      break;
    case ColorsMode:
      mode_text = "Colors Mode";
      break;
    case WorkLeftMode:
      mode_text = "Work Left Mode";
      break;
    case BotMode:
      mode_text = "Bot Mode";
      break;
    }

    DrawLine(screen_width/2, 0, screen_width/2, screen_height, WHITE);
    DrawLine(0, screen_height/2, screen_width, screen_height/2, WHITE);
    
    Vector2 text_size;
    text_size = MeasureTextEx(GetFontDefault(), mode_text, 20, 1.0f);
    DrawText(mode_text, screen_width - text_size.x - 10, 0, 20, WHITE);

    char* paused_text = pause ? "PAUSED" : "RUNNING";
    text_size = MeasureTextEx(GetFontDefault(), paused_text, 20, 1.0f);
    DrawText(paused_text, screen_width - text_size.x - 10, screen_height - text_size.y, 20, pause ? YELLOW : GREEN);

    char speed_str[10];
    sprintf(speed_str, "%.0f", logic_per_second);
    text_size = MeasureTextEx(GetFontDefault(), speed_str, 20, 1.0f);
    DrawText(speed_str, 0, screen_height - text_size.y, 20, WHITE);
    
    
    EndDrawing();
  }

  CloseWindow();

  return 0;
}
