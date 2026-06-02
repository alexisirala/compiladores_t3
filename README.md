Tarea 3 de compiladores

# Traductor JSON a XML

Este proyecto implementa un traductor de JSON simplificado a XML en C, como continuación de las Tareas 1 y 2.

## Uso

Compilar con:
```sh
gcc main.c anlex.c translator.c -o json_translator
```

Ejecutar con:
```sh
./json_translator fuente.txt output.xml
```

## Integrante

- Alexis Irala

## Descripción

- Reutiliza el analizador léxico de la Tarea 1
- Extiende el parser sintáctico de la Tarea 2
- Implementa traducción dirigida por sintaxis para generar XML
- Reporta errores con manejo Panic Mode
- Lee archivo JSON y genera su traducción a XML