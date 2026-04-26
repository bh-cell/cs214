#ifndef PROTOCOL_H
#define PROTOCOL_H

#define MAX_BODY 65536
#define MAX_FIELD 256

typedef struct {
    char version[2];
    char type[4];
    int body_len;
    char body[MAX_BODY];
} ParsedMessage;

int parse_message(const char *raw, ParsedMessage *msg);
int parse_msg_body(const char *body, char *recipient, char *message);
void build_msg(char *out, const char *sender, const char *recipient, const char *message);
void build_err(char *out, int code, const char *explanation);

int valid_name(const char *name);
int valid_status(const char *status);
int valid_chat_message(const char *msg);

#endif