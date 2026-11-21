#define true 1
#define false 0

typedef enum {
  VIM_NONE = 0,
  VIM_COUNT,
  VIM_OPERATOR,
  VIM_MOTION,
} VimCmdType;

typedef struct VimCmdNode {
  VimCmdType type;
  struct {
    size_t count;
    char op;
  } as;
} VimCmdNode;

typedef struct {
  VimCmdNode cmd[256];
  size_t cmds;
} VimState;

// vim grammar
// [count] [register] operator [count] motion/textobject
// for now let's only support `[count] operator [count] motion/textobject` to make it simpler

VimCmdNode *vim_mode_push_cmd(VimState *state){
  VimCmdNode *cmd = &state->cmd[state->cmds++];
  *cmd = (VimCmdNode){0};
  return cmd;
}

VimCmdNode *vim_mode_get_last_cmd(VimState *state){
  if(state->cmds > 0) return &state->cmd[state->cmds - 1];
  return NULL;
}

VimCmdNode *vim_mode_push_cmd_or_get_last(VimState *state){
  if(state->cmds > 0) return &state->cmd[state->cmds - 1];
  return vim_mode_push_cmd(state);
}

void vim_mode_x_input_hook(EditorCtx *ctx, UIState *state){
  EditorData data = {0};
  ed_fetch_persistent_data(ctx, &data);
  VimState *vim_state = *data.data;
  EditorCmd cmd = {0};

  Temp scratch = scratch_begin(NULL);

  if(key_match(OS_KEY_A)){
    feed_queue_info(str8_fmt(scratch.arena, "%zu %p", vim_state->cmds, vim_state));
  }

  int numeral = -1;    
  if(key_match(OS_KEY__0)) numeral = 0;
  if(key_match(OS_KEY__1)) numeral = 1;
  if(key_match(OS_KEY__2)) numeral = 2;
  if(key_match(OS_KEY__3)) numeral = 3;
  if(key_match(OS_KEY__4)) numeral = 4;
  if(key_match(OS_KEY__5)) numeral = 5;
  if(key_match(OS_KEY__6)) numeral = 6;
  if(key_match(OS_KEY__7)) numeral = 7;
  if(key_match(OS_KEY__8)) numeral = 8;
  if(key_match(OS_KEY__9)) numeral = 9;
  if(numeral != -1){
    VimCmdNode *cmd = vim_mode_get_last_cmd(vim_state);
    if(!cmd){
      cmd = vim_mode_push_cmd(vim_state);
      cmd->type = VIM_COUNT;
    }
    
    if(cmd->type != VIM_COUNT){
      cmd = vim_mode_push_cmd(vim_state);
      cmd->type = VIM_COUNT;
    }
    
    cmd->as.count *= 10;
    cmd->as.count += numeral;

    feed_queue_info(str8_fmt(scratch.arena, "%p %zu", cmd, cmd->as.count));
  }

  if(key_match(OS_KEY_J)){
    VimCmdNode *cmd = vim_mode_push_cmd(vim_state);
    cmd->type = VIM_OPERATOR;
    cmd->as.op = 'j';

    feed_queue_info(str8_fmt(scratch.arena, "%p %zu", cmd, cmd->as.op));
  }

  scratch_end(scratch);
}

void vim_mode_x_init_hook(EditorCtx *ctx, uint32_t from_recompile){
  EditorData data = {0};
  if (from_recompile) {
    ed_fetch_persistent_data(ctx, &data);
    VimState *vim_state = *data.data;
    // If the state has not been created, create it now.
    if (vim_state == NULL) {
      vim_state = push_array(data.arena, VimState, 1);
      *data.data = vim_state;
    }
    *vim_state = (VimState){0};
  } else {
    // Create the vim processor state.
    ed_new_persistent_data(ctx, &data);
    VimState *vim_state = push_array(data.arena, VimState, 1);
    *data.data = vim_state;
  }
}
