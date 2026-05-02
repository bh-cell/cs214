#ifndef PROTOCOL_H
#define PROTOCOL_H
#include <stddef.h> // size_t

#define MAX_MESSAGE_LEN 256
#define MAX_FIELDS 3
#define MAX_FIELD_LEN 75


typedef enum {
    MSG_OPEN,
    MSG_WAIT,
    MSG_NAME,
    MSG_PLAY,
    MSG_MOVE,
    MSG_OVER,
    MSG_FAIL,
    MSG_INVALID
} MessageType;

typedef struct {
    MessageType type;
    int length;
    int count; //the number of the field
    char fields[MAX_FIELDS][MAX_FIELD_LEN];
} NGPMsg;

typedef enum {
    OTHERS = -1,
    FAIL_INVALID = 10, //message can not be read -> close
    FAIL_LONG_NAME = 21, // player name too long -> close
    FAIL_ALREADY_PLAYING= 22, // player already playing a game ->c lose
    FAIL_ALREADY_OPEN = 23, // OPEN sent more than once -> close
    FAIL_NOT_PLAYING = 24, // MOVE sent before NAME -> close
    FAIL_IMPATIENT = 31, // MOVE during opponent's turn
    FAIL_PILE_INDEX = 32, // pile out of range
    FAIL_QUANTITY = 33  // quantity too large or too small

} ErrorCode;

int ngp_send_msg (int fd, MessageType type, int count, const char *fields[]);
int ngp_send_wait (int fd);
int ngp_send_name (int fd, int playerNo, const char *opponent);
int ngp_send_play (int fd, int next_player, const char *board_status);
int ngp_send_over (int fd, int winner, const char *board_over, const char *reason);
int ngp_send_fail (int fd, int code, const char *msg);
int ngp_read_msg (int fd, NGPMsg *out);


#endif