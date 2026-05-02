#ifndef PLAYER_H
#define PLAYER_H
#include <stddef.h> 

#define MAX_PLAYERS_NUM 64
#define MAX_NAME_LEN 75

typedef enum {
    STATE_NEW,       // just connected, not OPEN yet
    STATE_WAITING,   // sent OPEN, waiting for matching
    STATE_PLAYING    // already in a match (only this will be in the active_players[])
} PlayerState;

typedef struct {
    int fd;           
    char name[MAX_NAME_LEN]; 
    PlayerState state; 
    int has_opened;  
} Player;

extern Player waiting_queue[MAX_PLAYERS_NUM]; // using array to achieve waiting queue for the client socket
extern int waiting_count;

// whether a player is playing
extern Player active_players[MAX_PLAYERS_NUM];
extern int active_count;

int is_name_playing(const char *name);

/**
 * 注册一个新玩家（成功 OPEN 之后调用）
 * 返回 0 成功；-1 表示 active_players 已满
 */
int register_player(int fd, const char *name);

/**
 * 取消注册玩家（断开连接或比赛结束时调用）
 */
void unregister_player(int fd);

/**
 * 把玩家加入等待队列（成功 OPEN 但还没匹配到对手）
 * 返回 0 成功；-1 表示等待队列已满
 */
int enqueue_player(int fd, const char *name);

/**
 * 从等待队列取出最早进入的玩家（FIFO）
 * 返回 0 成功并通过 fd_out / name_out 输出结果；
 * 返回 -1 表示队列为空
 */
int dequeue_player(int *fd_out, char *name_out, size_t name_size);
Player* find_player_by_fd(int fd);

#endif /* MATCH_H */