#include "parser.h"

#include "error.h"

#include <assert.h>
#include <string.h>

typedef struct Cursor {
    char *at;
    char op;
} Cursor;

typedef struct Parser {
    Cursor cursor;
    CommandList *list;
    size_t count;
    Command *command;
} Parser;

typedef enum TokenKind { TOKEN_END, TOKEN_WORD, TOKEN_OPERATOR } TokenKind;

/* NUL-terminate the current word; save a glued operator for the next pass. */
static void finish_word(Cursor *cursor) {
    char *end = cursor->at + strcspn(cursor->at, " \t\n>&");
    char delim = *end;

    if (delim == '>' || delim == '&') {
        cursor->op = delim;
        *end = '\0';
        cursor->at = end + 1;
    } else if (delim != '\0') {
        *end = '\0';
        cursor->at = end + 1;
    } else {
        cursor->at = end;
    }
}

/* Advance to the next word or glued/standalone operator. */
static TokenKind next_token(Cursor *cursor, char *op) {
    if (cursor->op != '\0') {
        *op = cursor->op;
        cursor->op = '\0';
        return TOKEN_OPERATOR;
    }
    cursor->at += strspn(cursor->at, " \t");
    if (*cursor->at == '\0' || *cursor->at == '\n') {
        return TOKEN_END;
    }
    if (*cursor->at != '>' && *cursor->at != '&') {
        return TOKEN_WORD;
    }
    *op = *cursor->at;
    cursor->at++;
    return TOKEN_OPERATOR;
}

static ErrorKind parse_word(Parser *parser) {
    if (parser->command->redirect != NULL) {
        return ERR_REDIRECT_SYNTAX;
    }
    if (parser->command->argc >= (size_t)MAX_ARGS) {
        return ERR_TOO_MANY_ARGS;
    }
    parser->command->args[parser->command->argc] = parser->cursor.at;
    parser->command->argc++;
    finish_word(&parser->cursor);
    return ERR_NONE;
}

static ErrorKind parse_ampersand(Parser *parser) {
    /* Both sides of & must be real commands. */
    if (parser->command->argc == 0) {
        return ERR_EMPTY_COMMAND;
    }
    parser->count++;
    if (parser->count >= (size_t)MAX_COMMANDS) {
        return ERR_TOO_MANY_COMMANDS;
    }
    parser->command = &parser->list->commands[parser->count];
    parser->command->argc = 0;
    parser->command->redirect = NULL;
    return ERR_NONE;
}

static ErrorKind parse_redirect(Parser *parser) {
    /* '>' needs a command word, one target, and no earlier target. */
    if (parser->command->argc == 0 || parser->command->redirect != NULL) {
        return ERR_REDIRECT_SYNTAX;
    }
    parser->cursor.at += strspn(parser->cursor.at, " \t");
    if (*parser->cursor.at == '\0' || *parser->cursor.at == '\n' || *parser->cursor.at == '>' ||
        *parser->cursor.at == '&') {
        return ERR_REDIRECT_SYNTAX;
    }
    parser->command->redirect = parser->cursor.at;
    finish_word(&parser->cursor);
    return ERR_NONE;
}

/*
 * Parse one line in place. '>' and '&' are standalone operators even without
 * surrounding whitespace; a malformed line reports one error and runs nothing.
 */
ErrorKind parse_line(char *line, CommandList *list) {
    Parser parser;
    ErrorKind error;

    assert(line != NULL);
    assert(list != NULL);
    parser = (Parser){{line, '\0'}, list, 0, &list->commands[0]};
    parser.command->argc = 0;
    parser.command->redirect = NULL;

    for (;;) {
        char op = '\0';
        TokenKind kind = next_token(&parser.cursor, &op);

        if (kind == TOKEN_END) {
            break;
        }
        if (kind == TOKEN_WORD) {
            error = parse_word(&parser);
        } else if (op == '&') {
            error = parse_ampersand(&parser);
        } else {
            error = parse_redirect(&parser);
        }
        if (error != ERR_NONE) {
            return error;
        }
    }

    /* Trailing '&' leaves the last command empty. */
    if (parser.count > 0 && parser.command->argc == 0) {
        return ERR_EMPTY_COMMAND;
    }
    /* Blank or whitespace-only line: valid, nothing to run. */
    if (parser.count == 0 && parser.command->argc == 0) {
        list->count = 0;
        return ERR_NONE;
    }
    assert(parser.count < (size_t)MAX_COMMANDS);
    for (size_t i = 0; i <= parser.count; i++) {
        list->commands[i].args[list->commands[i].argc] = NULL;
    }
    list->count = parser.count + 1;
    return ERR_NONE;
}
