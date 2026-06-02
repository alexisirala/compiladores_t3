#include <stdio.h>
#include <stdlib.h>
#include "translator.h"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        printf("Uso: %s <archivo_json> <archivo_xml>\n", argv[0]);
        return 1;
    }
    
    const char* source_file = argv[1];
    const char* output_file = argv[2];
    
    Translator* translator = createTranslator(source_file, output_file);
    if (!translator) {
        printf("No se pudo abrir uno de los archivos.\n");
        return 1;
    }
    
    bool result = translateJSON(translator);
    
    if (translator->has_errors) {
        printf("Se encontraron %d error(es) sintáctico(s).\n", translator->error_count);
    }
    
    destroyTranslator(translator);
    return result ? 0 : 1;
}