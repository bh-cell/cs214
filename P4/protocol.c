#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "protocol.h"

// Example raw message: 1|MSG|20||#all|Hello, world!|
// parse each part of raw separated by | and store ParsedMessage struct
int parse_message(const char *raw, ParsedMessage *msg) {
    if (!raw || !msg) return 0;

    const char *p1 = strchr(raw, '|');
    if(!p1) return 0;

    const char *p2 = strchr(p1 + 1, '|');
    if(!p2) return 0;
    const char *p3 = strchr(p2 + 1, '|');
    if(!p3) return 0;

    const char *end = strrchr(raw, '|');
    if (!end || end <= p3) return 0;

    // VERSION
    int vlen = p1 - raw;
    if (vlen <= 0 || vlen >= (int)sizeof(msg->version)) return 0;

    strncpy(msg->version, raw, vlen);
    msg->version[vlen] = '\0';

    // TYPE
    int tlen = p2 - (p1 + 1);
    if (tlen <= 0 || tlen >= (int)sizeof(msg->type)) return 0;

    strncpy(msg->type, p1 + 1, tlen);
    msg->type[tlen] = '\0';

    // LENGTH
    char lenbuf[32];
    int llen = p3 - (p2 + 1);
    if (llen <= 0 || llen >= (int)sizeof(lenbuf)) return 0;

    strncpy(lenbuf, p2 + 1, llen);
    lenbuf[llen] = '\0';

    msg->body_len = atoi(lenbuf);

    // BODY (INCLUDES FINAL '|')
    const char *body_start = p3 + 1;
    size_t blen = (size_t) msg->body_len;
    
    if (blen == 0 || blen >= MAX_BODY) return 0;

    memcpy(msg->body, body_start, blen);
    msg->body[blen] = '\0';

    return 1;
}

// Example body message: |#all|Hello, world!|
// parse each part of body to identify recipient and message
int parse_msg_body(const char *body, char *recipient, char *message) {
    if (body[0] != '|') return 0;

    const char *second = strchr(body + 1, '|');
    if (!second) return 0;

    strncpy(recipient, body + 1, second - (body + 1));
    recipient[second - (body + 1)] = '\0';

    strcpy(message, second + 1);

    int len = strlen(message);
    if (len > 0 && message[len - 1] == '|') {
        message[len - 1] = '\0';
    }

    return 1;
}

void build_msg(char *out, const char *sender, const char *recipient, const char *message) {

    int body_len = strlen(sender) + strlen(recipient) + strlen(message) + 3;

    sprintf(out, "1|MSG|%d|%s|%s|%s|", body_len, sender, recipient, message);
}

void build_err(char *out, int code, const char *explanation) {
    int body_len = snprintf(NULL, 0, "%d|%s|", code, explanation);

    sprintf(out, "1|ERR|%d|%d|%s|", body_len, code, explanation);
}

int valid_name(const char *name) { // -1 if illegal character, 0 if too long or short, 1 if valid
    int len = strlen(name);
    if (len < 1 || len > 32) return 0;

    for (int i = 0; i < len; i++) {
        char c = name[i];
        if(!(isalnum(c) || c == '-' || c == '_' )) return -1;
    }
    
    return 1;
}

int valid_status(const char *status) { // -1 if illegal character, 0 if too long or short, 1 if valid
    int len = strlen(status);
    if (len > 64) return 0;

    for (int i = 0; i < len; i++) {
        if (status[i] < 32 || status[i] > 126) {
            return -1;
        }
    }
    return 1;
}


int valid_chat_message(const char *msg) { // -1 if illegal character, 0 if too long or short, 1 if valid
    int len = strlen(msg);

    if (len < 1 || len > 80) return 0;

    for (int i = 0; i < len; i++) {
        if (msg[i] < 32 || msg[i] > 126) {
            return -1;
        }
    }

    return 1;
}