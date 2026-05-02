//Nim Protocol Format:
#include "protocol.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>   // read, write
#include <stdlib.h>   // atoi, strtol
#include <errno.h>
#include <ctype.h>




static const char *type_to_string(MessageType t) { //convert enum into string when sending
    switch (t) {
    case MSG_OPEN:  return "OPEN";
    case MSG_WAIT:  return "WAIT";
    case MSG_NAME:  return "NAME";
    case MSG_PLAY:  return "PLAY";
    case MSG_MOVE:  return "MOVE";
    case MSG_OVER:  return "OVER";
    case MSG_FAIL:  return "FAIL";
    default:        return "INVL"; 
    }
}

static MessageType string_to_type(const char *s) { //convert enum into string when reading
    if (strcmp(s, "OPEN") == 0) return MSG_OPEN;
    if (strcmp(s, "WAIT") == 0) return MSG_WAIT;
    if (strcmp(s, "NAME") == 0) return MSG_NAME;
    if (strcmp(s, "PLAY") == 0) return MSG_PLAY;
    if (strcmp(s, "MOVE") == 0) return MSG_MOVE;
    if (strcmp(s, "OVER") == 0) return MSG_OVER;
    if (strcmp(s, "FAIL") == 0) return MSG_FAIL;
    return MSG_INVALID;
}


static int set_fields(MessageType t) { // returns the number of fields that a message should have
    switch (t) {
    case MSG_OPEN:  return 1;
    case MSG_WAIT:  return 0;
    case MSG_NAME:  return 2;
    case MSG_PLAY:  return 2;
    case MSG_MOVE:  return 2;
    case MSG_OVER:  return 3;
    case MSG_FAIL:  return 1;
    default:        return -1;
    }
}


static int write_all_to_socket (int fd, const char *buffer, size_t nbytes) {
    size_t written = 0;

    while (written < nbytes) {
        ssize_t unwritten = write(fd, buffer + written, nbytes - written); // write the remaining length starting from the unwritten part in the buffer

        
        if (unwritten < 0) {
            if (errno == EINTR) continue; //write is interrupted by a signal -> retry
            return -1; // other errno
        }

        if (unwritten == 0) return -1; // write 0 bit -> falut
        
        //only write more than 0 bit can continue
        written += (size_t)unwritten;
    }
    return 0;
}

int ngp_send_msg (int fd, MessageType type, int count, const char *fields[]) {
    const char *type_string = type_to_string(type);

    //check whether the number of fields is valid
    if (count < 0 || count > MAX_FIELDS) return -1;

    char msg_body[MAX_MESSAGE_LEN];
    char final_msg[MAX_MESSAGE_LEN];
    


    // build the message's body string: "TYPE|field1|field2|...|"
    
    //1. Write the type into msg_body
    int length = snprintf(msg_body, sizeof(msg_body), "%s|", type_string);
    if (length < 0 || length >= (int)sizeof(msg_body)) return -1;


    //2. continue adding fields
    for (int i = 0; i < count; i++) {
        int mb = snprintf(msg_body + length, sizeof(msg_body) - length, "%s|", fields[i]);
        if (mb < 0 || mb >= (int)sizeof(msg_body)) return -1;
        length += mb;
    }

    if (length > 99) return -1;


    //3. build the complete field
    int complete_field = snprintf(final_msg, sizeof(final_msg), "0|%02d|%s", length, msg_body);
    if (complete_field < 0 || complete_field >= (int)sizeof(final_msg)) return -1;

    //write to the socket
    return write_all_to_socket(fd, final_msg, (size_t)complete_field);
}


//helper functions

//1. wait - 0 field
int ngp_send_wait (int fd){
    return ngp_send_msg(fd, MSG_WAIT, 0, NULL);
}

//2. name - 2 fields
int ngp_send_name (int fd, int playerNo, const char *opponent){
    char playerNo_str[4];
    snprintf(playerNo_str, sizeof(playerNo_str), "%d", playerNo);

    const char *fields[2];
    fields[0] = playerNo_str;
    fields[1] = opponent;

    return ngp_send_msg(fd, MSG_NAME, 2, fields);
}

//3. play - 2 fields
int ngp_send_play (int fd, int next_player, const char *board_status){
    char next_player_str[4];
    snprintf(next_player_str, sizeof(next_player_str), "%d", next_player);

    const char *fields[2];
    fields[0] = next_player_str;
    fields[1] = board_status;

    return ngp_send_msg(fd, MSG_PLAY, 2, fields);
}

//4. over - 3 fields
int ngp_send_over (int fd, int winner, const char *board_over, const char *reason){
    char winner_str[4];
    snprintf(winner_str, sizeof(winner_str), "%d", winner);

    const char *fields[3];
    fields[0] = winner_str;
    fields[1] = board_over;
    fields[2] = (reason == NULL ? "" : reason);

    return ngp_send_msg(fd, MSG_OVER, 3, fields);
}

//5. fail - 1 field
int ngp_send_fail (int fd, int code, const char *msg){
    char code_str[MAX_FIELD_LEN];
    snprintf(code_str, sizeof(code_str), "%d %s", code, msg);

    const char *fields[1];
    fields[0] = code_str;

    return ngp_send_msg(fd, MSG_FAIL, 1, fields);
}

// 1 disconnect; -1 error

//One read() operation does not guarantee full reading, so we need to loop ourselves until we have read enough nbytes
static int read_all_to_socket(int fd, char *buffer, size_t nbytes){
    size_t total = 0;
    
    while (total < nbytes){
        ssize_t n = read (fd, buffer + total, nbytes - total);
        if (n == 0){ //client end the connection 
            return 1;//(total == 0) ? 1 : -1; //EOF: If no bytes have been read so far, return 1. Otherwise, it will be regarded as an io error.
        }
        if (n < 0) {
            if (errno == EINTR) continue; //write is interrupted by a signal -> retry
            return -1; // other errno
        }
        total += (size_t)n;
    }
    return (int)total; // will equal to nbytes

}
//bread down
int ngp_read_msg (int fd, NGPMsg *out){ 
    char header[5]; // version(1) + '|' + len(2) + '|'  = 5 bytes
    
    //firstly, read the first 5 bytes -> header
    int n = read_all_to_socket(fd, header, sizeof(header));
    if (n == 1) return 1;  // EOF: The other end closed the connection before sending any message 干净 EOF，啥都没读到
    if (n < 0) return -1; 
    //check framing
    char version = header[0];
    if (!isdigit((unsigned char)version) || header[1] != '|') return FAIL_INVALID; // framing error -> FAIL 10 Invalid

    char len_digit_1 = header[2];
    char len_digit_2 = header[3];
    if (!isdigit((unsigned char)len_digit_1) || !isdigit((unsigned char)len_digit_2) || header[4] != '|') return FAIL_INVALID; // framing error -> FAIL 10 Invalid

    int length = (len_digit_1 - '0') * 10 + (len_digit_2 - '0'); //As long as char participates in arithmetic operations, it will be "integer promotion" (Once involved in arithmetic operations (+, -, *, /), char will be automatically upgraded to int for calculation.)
    if (length < 1 || length > 99 || length > MAX_MESSAGE_LEN) return FAIL_INVALID; // framing error -> FAIL 10 Invalid


    //read the payload (after length)
    char buf[MAX_MESSAGE_LEN];
    n = read_all_to_socket(fd, buf, (size_t)length);
    if (n < 0) return -1; 
    if (n == 0) return 1;// n==0  the connection was disconnected when the payload was being read. a half-message
    if (length < 5) return FAIL_INVALID;//At least 5 bytes: TYPE(4) + '/'
    if (buf[length - 1] != '|') return FAIL_INVALID; // the last one must be '|'
    
    char type_string[5]; //extract TYPE
    memcpy(type_string, buf, 4);
    type_string[4] = '\0';
    MessageType type = string_to_type(type_string);

    if (type == MSG_INVALID) return FAIL_INVALID;
    if (buf[4] != '|') return FAIL_INVALID;

    // cut the field
    int expected = set_fields(type);
    if (expected < 0) return FAIL_INVALID;

    int count = 0;
    int start_idx = 5; // The starting position of the current field (after "TYPE|")
    int i;
    for (i = 5; i < length; i++) { //
        if (buf[i] == '|') {
            int field_len = i - start_idx; // not include'|' ----- i-start_idx+1-1
            if (field_len < 0) {
                return FAIL_INVALID;
            }
            if (field_len >= MAX_FIELD_LEN) {
                // The field is too long (for example, the name exceeds MAX_FIELD_LEN)
                return FAIL_INVALID;
            }
            if (count >= MAX_FIELDS) {
                // The number of fields exceeds the upper limit we allow
                return FAIL_INVALID;
            }
            // copy to out->fields[count]
            memcpy(out->fields[count], &buf[start_idx], (size_t)field_len);
            out->fields[count][field_len] = '\0';

            count++;
            start_idx = i + 1; // The starting point of the next field
        }
    }
    // check the number of the fields
    if (count != expected) {
        return FAIL_INVALID;
    }

    // fill in the struct NGPMsg out
    out->type   = type;
    out->length = length;
    out->count  = count;

    return 0; //success


}