#!/usr/bin/env python3
import re
import os

# --- Configuración ---
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
CPP_SOURCE_FILE = os.path.join(SCRIPT_DIR, 'mainwindow.cpp')
OUTPUT_MD_FILE = os.path.join(SCRIPT_DIR, 'HELP.md')

# --- Plantilla de Ayuda ---
HELP_TEMPLATE = """# Ayuda de Markdown Visualizer

Este es un visor de Markdown rápido y minimalista, controlado por teclado y diseñado siguiendo la filosofía UNIX.

## Uso

```bash
# Abrir un archivo específico
MarkdownVisualizer archivo.md

# Abrir el primer .md en un directorio
MarkdownVisualizer .

# Mostrar esta ayuda
MarkdownVisualizer -h
```

## Atajos de Teclado

{}

## Modo Comando

Pulsar **:** o **/** para entrar en el modo de entrada en la barra de estado.

- **`:` (Modo Comando)**
  - **`:o <ruta>`** o **`:open <ruta>`**: Abrir un nuevo archivo.
  - **`:q`** o **`:quit`**: Cerrar la aplicación.

- **`/` (Modo Búsqueda)**
  - Escribir el término y pulsar **Enter** para buscar.
  - **n**: Ir a la siguiente coincidencia.
  - **N (Shift + n)**: Ir a la coincidencia anterior.

- **`Escape`**: Salir del modo de entrada o cerrar la aplicación.
"""

def parse_cpp_for_help():
    """Lee el archivo C++ y extrae los comentarios de ayuda."""
    shortcuts = {}
    try:
        with open(CPP_SOURCE_FILE, 'r') as f:
            content = f.read()

        # Regex para encontrar comentarios de ayuda
        # Formato: // HELP: <Teclas> - <Descripción>
        pattern = re.compile(r'// HELP: (.*?) - (.*)')
        matches = pattern.findall(content)

        for keys, description in matches:
            # Agrupar por descripción para combinar teclas
            if description not in shortcuts:
                shortcuts[description] = []
            shortcuts[description].extend([k.strip() for k in keys.split(',')])

    except FileNotFoundError:
        print(f"Error: No se pudo encontrar el archivo fuente '{CPP_SOURCE_FILE}'.")
        return None

    return shortcuts

def format_shortcuts_to_markdown(shortcuts):
    """Formatea los atajos a una tabla de Markdown."""
    if not shortcuts:
        return "No se encontraron atajos."

    lines = []
    for description, keys in shortcuts.items():
        # Formatear las teclas con `<code>` para un mejor estilo
        formatted_keys = ', '.join([f"`{key}`" for key in sorted(list(set(keys)))])
        lines.append(f"- **{formatted_keys}**: {description}")
    
    return '\n'.join(sorted(lines))

def main():
    """Función principal para generar el archivo de ayuda."""
    print(f"Generando '{OUTPUT_MD_FILE}' desde '{CPP_SOURCE_FILE}'...")
    shortcuts = parse_cpp_for_help()
    if shortcuts is not None:
        markdown_table = format_shortcuts_to_markdown(shortcuts)
        final_content = HELP_TEMPLATE.format(markdown_table)
        with open(OUTPUT_MD_FILE, 'w') as f:
            f.write(final_content)
        print("Archivo de ayuda generado con éxito.")

if __name__ == '__main__':
    main()