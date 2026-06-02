#ifndef TRANSLATOR_H
#define TRANSLATOR_H

#include "anlex.h"
#include <stdbool.h>

typedef struct {
    FILE* source_file;
    FILE* output_file;
    Token current_token;
    bool has_errors;
    int error_count;
    int line_number;
    char current_line[1024];
    int char_position;
    int indent_level;
} Translator;

// Funciones principales del traductor
Translator* createTranslator(const char* source_filename, const char* output_filename);
void destroyTranslator(Translator* translator);
bool translateJSON(Translator* translator);

// Funciones de traducción para cada no terminal
bool translateElement(Translator* translator, const char* tag_name);
bool translateArray(Translator* translator, const char* tag_name);
bool translateElementList(Translator* translator);
bool translateObject(Translator* translator, const char* tag_name);
bool translateAttributesList(Translator* translator);
bool translateAttribute(Translator* translator);
bool translateAttributeValue(Translator* translator, const char* attr_name);

// Funciones de utilidad
Token readNextToken(Translator* translator);
bool match(Translator* translator, TokenType expected);
bool expect(Translator* translator, TokenType expected);
void reportError(Translator* translator, const char* message);
void panicMode(Translator* translator);
void synchronize(Translator* translator);

// Funciones XML
void writeIndent(Translator* translator);
void writeOpenTag(Translator* translator, const char* tag_name);
void writeCloseTag(Translator* translator, const char* tag_name);
void writeValue(Translator* translator, const char* value);

#endif