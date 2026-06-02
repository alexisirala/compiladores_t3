#include "translator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Crear un nuevo traductor
Translator* createTranslator(const char* source_filename, const char* output_filename) {
    Translator* translator = (Translator*)malloc(sizeof(Translator));
    if (!translator) return NULL;
    
    translator->source_file = fopen(source_filename, "r");
    if (!translator->source_file) {
        free(translator);
        return NULL;
    }
    
    translator->output_file = fopen(output_filename, "w");
    if (!translator->output_file) {
        fclose(translator->source_file);
        free(translator);
        return NULL;
    }
    
    translator->has_errors = false;
    translator->error_count = 0;
    translator->line_number = 1;
    translator->char_position = 0;
    translator->indent_level = 0;
    
    // Inicializar la línea actual
    strcpy(translator->current_line, "");
    
    // Leer la primera línea
    if (!fgets(translator->current_line, sizeof(translator->current_line), translator->source_file)) {
        translator->current_token.type = EOF_TOKEN;
        translator->current_token.line = 1;
        translator->current_token.column = 0;
        strcpy(translator->current_token.value, "");
    } else {
        translator->current_token = readNextToken(translator);
    }
    
    return translator;
}

void destroyTranslator(Translator* translator) {
    if (translator) {
        if (translator->source_file) fclose(translator->source_file);
        if (translator->output_file) fclose(translator->output_file);
        free(translator);
    }
}

// Leer el siguiente token del archivo fuente
Token readNextToken(Translator* translator) {
    Token token;
    token.line = translator->line_number;
    token.column = translator->char_position;
    strcpy(token.value, "");
    
    int len = strlen(translator->current_line);
    
    while (translator->char_position < len) {
        char c = translator->current_line[translator->char_position];
        
        // Saltar espacios en blanco
        if (isspace(c)) {
            translator->char_position++;
            continue;
        }
        
        // Signos de puntuación
        switch (c) {
            case '[':
                token.type = L_CORCHETE;
                strcpy(token.value, "[");
                translator->char_position++;
                return token;
            case ']':
                token.type = R_CORCHETE;
                strcpy(token.value, "]");
                translator->char_position++;
                return token;
            case '{':
                token.type = L_LLAVE;
                strcpy(token.value, "{");
                translator->char_position++;
                return token;
            case '}':
                token.type = R_LLAVE;
                strcpy(token.value, "}");
                translator->char_position++;
                return token;
            case ',':
                token.type = COMA;
                strcpy(token.value, ",");
                translator->char_position++;
                return token;
            case ':':
                token.type = DOS_PUNTOS;
                strcpy(token.value, ":");
                translator->char_position++;
                return token;
            case '"': { // Cadena de texto
                int start = translator->char_position + 1;
                int end = start;
                while (end < len && translator->current_line[end] != '"') {
                    end++;
                }
                if (end < len) {
                    token.type = STRING;
                    strncpy(token.value, &translator->current_line[start], end - start);
                    token.value[end - start] = '\0';
                    translator->char_position = end + 1;
                    return token;
                } else {
                    token.type = ERR_LEX;
                    strcpy(token.value, "unclosed_string");
                    translator->char_position = len;
                    return token;
                }
            }
        }
        
        // Números
        if (isdigit(c) || (c == '-' && translator->char_position + 1 < len && 
                          isdigit(translator->current_line[translator->char_position + 1]))) {
            int start = translator->char_position;
            int end = start;
            
            if (translator->current_line[end] == '-') end++;
            while (end < len && isdigit(translator->current_line[end])) end++;
            if (end < len && translator->current_line[end] == '.') { // Decimal
                end++;
                while (end < len && isdigit(translator->current_line[end])) end++;
            }
            if (end < len && (translator->current_line[end] == 'e' || translator->current_line[end] == 'E')) { // Notación científica
                end++;
                if (end < len && (translator->current_line[end] == '+' || translator->current_line[end] == '-')) end++;
                while (end < len && isdigit(translator->current_line[end])) end++;
            }
            
            token.type = NUMBER;
            strncpy(token.value, &translator->current_line[start], end - start);
            token.value[end - start] = '\0';
            translator->char_position = end;
            return token;
        }
        
        // Literales true/false/null
        if (strncmp(&translator->current_line[translator->char_position], "true", 4) == 0 ||
            strncmp(&translator->current_line[translator->char_position], "TRUE", 4) == 0) {
            token.type = PR_TRUE;
            strcpy(token.value, "true");
            translator->char_position += 4;
            return token;
        }
        
        if (strncmp(&translator->current_line[translator->char_position], "false", 5) == 0 ||
            strncmp(&translator->current_line[translator->char_position], "FALSE", 5) == 0) {
            token.type = PR_FALSE;
            strcpy(token.value, "false");
            translator->char_position += 5;
            return token;
        }
        
        if (strncmp(&translator->current_line[translator->char_position], "null", 4) == 0 ||
            strncmp(&translator->current_line[translator->char_position], "NULL", 4) == 0) {
            token.type = PR_NULL;
            strcpy(token.value, "null");
            translator->char_position += 4;
            return token;
        }
        
        // Carácter no reconocido
        token.type = ERR_LEX;
        token.value[0] = c;
        token.value[1] = '\0';
        translator->char_position++;
        return token;
    }
    
    // Fin de línea, leer siguiente línea
    translator->char_position = 0;
    if (fgets(translator->current_line, sizeof(translator->current_line), translator->source_file)) {
        translator->line_number++;
        return readNextToken(translator);
    }
    
    // Fin de archivo
    token.type = EOF_TOKEN;
    strcpy(token.value, "");
    return token;
}

bool match(Translator* translator, TokenType expected) {
    return translator->current_token.type == expected;
}

bool expect(Translator* translator, TokenType expected) {
    if (match(translator, expected)) {
        translator->current_token = readNextToken(translator);
        return true;
    }
    
    char error_msg[256];
    snprintf(error_msg, sizeof(error_msg), 
             "Se esperaba %s pero se encontró %s en línea %d", 
             token_to_string(expected), 
             token_to_string(translator->current_token.type),
             translator->current_token.line);
    reportError(translator, error_msg);
    return false;
}

void reportError(Translator* translator, const char* message) {
    printf("ERROR SINTÁCTICO: %s\n", message);
    translator->has_errors = true;
    translator->error_count++;
}

void panicMode(Translator* translator) {
    // Implementación del Panic Mode
    // Saltamos tokens hasta encontrar un punto de sincronización
    while (!match(translator, EOF_TOKEN)) {
        // Puntos de sincronización: después de comas, llaves, corchetes
        if (match(translator, COMA) || 
            match(translator, R_LLAVE) || 
            match(translator, R_CORCHETE) ||
            match(translator, L_LLAVE) ||
            match(translator, L_CORCHETE)) {
            break;
        }
        translator->current_token = readNextToken(translator);
    }
}

void synchronize(Translator* translator) {
    panicMode(translator);
    // Si encontramos una coma, la consumimos para continuar con el siguiente elemento
    if (match(translator, COMA)) {
        translator->current_token = readNextToken(translator);
    }
}

// Funciones de escritura XML
void writeIndent(Translator* translator) {
    for (int i = 0; i < translator->indent_level; i++) {
        fprintf(translator->output_file, "\t");
    }
}

void writeOpenTag(Translator* translator, const char* tag_name) {
    writeIndent(translator);
    fprintf(translator->output_file, "<%s>\n", tag_name);
    translator->indent_level++;
}

void writeCloseTag(Translator* translator, const char* tag_name) {
    translator->indent_level--;
    writeIndent(translator);
    fprintf(translator->output_file, "</%s>\n", tag_name);
}

void writeValue(Translator* translator, const char* value) {
    writeIndent(translator);
    fprintf(translator->output_file, "%s\n", value);
}

// json => element eof
bool translateJSON(Translator* translator) {
    // El JSON es simplemente un objeto en la raíz
    if (match(translator, L_LLAVE)) {
        if (!expect(translator, L_LLAVE)) {
            return false;
        }
        
        // Verificar si es un objeto vacío
        if (match(translator, R_LLAVE)) {
            writeIndent(translator);
            fprintf(translator->output_file, "<root></root>\n");
            translator->current_token = readNextToken(translator);
            return true;
        }
        
        // Obtener el primer atributo
        if (match(translator, STRING)) {
            char root_tag[256];
            strcpy(root_tag, translator->current_token.value);
            translator->current_token = readNextToken(translator);
            
            if (!expect(translator, DOS_PUNTOS)) {
                return false;
            }
            
            // El valor debe ser un array para el caso de "personas"
            if (match(translator, L_CORCHETE)) {
                writeOpenTag(translator, root_tag);
                bool result = translateArray(translator, "");
                writeCloseTag(translator, root_tag);
                
                // No debe haber más atributos después
                if (result && match(translator, COMA)) {
                    reportError(translator, "Se encontraron atributos adicionales inesperados");
                    result = false;
                }
                
                if (result) {
                    result = expect(translator, R_LLAVE);
                }
                
                return result;
            } else {
                reportError(translator, "Se esperaba un array como valor del atributo raíz");
                return false;
            }
        }
    }
    
    reportError(translator, "Se esperaba un objeto '{' como elemento raíz");
    return false;
}

// element => object | array
bool translateElement(Translator* translator, const char* tag_name) {
    if (match(translator, L_LLAVE)) {
        return translateObject(translator, tag_name);
    } else if (match(translator, L_CORCHETE)) {
        return translateArray(translator, tag_name);
    } else {
        reportError(translator, "Se esperaba un objeto '{' o un array '['");
        panicMode(translator);
        return false;
    }
}

// object => {attributes-list} | {}
bool translateObject(Translator* translator, const char* tag_name) {
    if (!expect(translator, L_LLAVE)) {
        return false;
    }
    
    // Verificar si es un objeto vacío
    if (match(translator, R_LLAVE)) {
        writeIndent(translator);
        fprintf(translator->output_file, "<%s></%s>\n", tag_name, tag_name);
        translator->current_token = readNextToken(translator);
        return true;
    }
    
    // Para el objeto raíz, el tag_name se determina por el primer atributo
    if (strcmp(tag_name, "root") == 0) {
        // Peek al primer atributo para obtener el nombre del tag raíz
        if (match(translator, STRING)) {
            char root_tag[256];
            strcpy(root_tag, translator->current_token.value);
            writeOpenTag(translator, root_tag);
            
            bool result = translateAttributesList(translator);
            
            if (result) {
                result = expect(translator, R_LLAVE);
            }
            
            writeCloseTag(translator, root_tag);
            return result;
        }
    } else {
        writeOpenTag(translator, tag_name);
        
        bool result = translateAttributesList(translator);
        
        if (result) {
            result = expect(translator, R_LLAVE);
        } else {
            synchronize(translator);
            if (match(translator, R_LLAVE)) {
                translator->current_token = readNextToken(translator);
            }
        }
        
        writeCloseTag(translator, tag_name);
        return result;
    }
    
    return false;
}

// attributes-list => attribute-list , attribute | attribute
bool translateAttributesList(Translator* translator) {
    bool result = translateAttribute(translator);
    
    while (match(translator, COMA) && result) {
        translator->current_token = readNextToken(translator);
        
        if (!translateAttribute(translator)) {
            result = false;
            synchronize(translator);
        }
    }
    
    return result;
}

// attribute => attribute-name : attribute-value
bool translateAttribute(Translator* translator) {
    if (!match(translator, STRING)) {
        reportError(translator, "Se esperaba una cadena como nombre de atributo");
        return false;
    }
    
    char attr_name[256];
    strcpy(attr_name, translator->current_token.value);
    translator->current_token = readNextToken(translator);
    
    if (!expect(translator, DOS_PUNTOS)) {
        return false;
    }
    
    return translateAttributeValue(translator, attr_name);
}

// attribute-value => element | string | number | true | false | null
bool translateAttributeValue(Translator* translator, const char* attr_name) {
    if (match(translator, L_LLAVE) || match(translator, L_CORCHETE)) {
        // Si attr_name está vacío, es porque estamos manejando el contenido raíz
        if (strlen(attr_name) == 0) {
            if (match(translator, L_LLAVE)) {
                return translateObject(translator, "content");
            } else {
                return translateArray(translator, "content");
            }
        } else {
            return translateElement(translator, attr_name);
        }
    } else if (match(translator, STRING)) {
        if (strlen(attr_name) > 0) {
            writeIndent(translator);
            fprintf(translator->output_file, "<%s>\"%s\"</%s>\n", attr_name, translator->current_token.value, attr_name);
        }
        translator->current_token = readNextToken(translator);
        return true;
    } else if (match(translator, NUMBER) || 
               match(translator, PR_TRUE) ||
               match(translator, PR_FALSE) ||
               match(translator, PR_NULL)) {
        if (strlen(attr_name) > 0) {
            writeIndent(translator);
            fprintf(translator->output_file, "<%s>%s</%s>\n", attr_name, translator->current_token.value, attr_name);
        }
        translator->current_token = readNextToken(translator);
        return true;
    } else {
        reportError(translator, "Se esperaba un valor válido (objeto, array, string, number, true, false, null)");
        return false;
    }
}

// array => [element-list] | []
bool translateArray(Translator* translator, const char* tag_name) {
    if (!expect(translator, L_CORCHETE)) {
        return false;
    }
    
    // Si tag_name está vacío, no escribimos tags de apertura/cierre para el array
    bool write_tags = (strlen(tag_name) > 0);
    
    // Verificar si es un array vacío
    if (match(translator, R_CORCHETE)) {
        translator->current_token = readNextToken(translator);
        if (write_tags) {
            // Para arrays vacíos, escribir en una sola línea sin contenido
            writeIndent(translator);
            fprintf(translator->output_file, "<%s></%s>\n", tag_name, tag_name);
        }
        return true;
    }
    
    if (write_tags) {
        writeOpenTag(translator, tag_name);
    }
    
    bool result = translateElementList(translator);
    
    if (result) {
        result = expect(translator, R_CORCHETE);
    } else {
        synchronize(translator);
        if (match(translator, R_CORCHETE)) {
            translator->current_token = readNextToken(translator);
        }
    }
    
    if (write_tags) {
        writeCloseTag(translator, tag_name);
    }
    return result;
}

// element-list => element-list , element | element
bool translateElementList(Translator* translator) {
    // Cada elemento del array se envuelve en un tag "item"
    bool result = translateElement(translator, "item");
    
    while (match(translator, COMA) && result) {
        translator->current_token = readNextToken(translator);
        
        if (!translateElement(translator, "item")) {
            result = false;
            synchronize(translator);
        }
    }
    
    return result;
}