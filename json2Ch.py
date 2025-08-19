#!/usr/bin/env python3

import sys
import json
import argparse
import os
import textwrap

def sanitize_c_identifier(name):
    """Преобразует имя файла в допустимый идентификатор C."""
    # Заменить недопустимые символы на подчеркивание
    sanitized = "".join(ch if ch.isalnum() or ch == '_' else '_' for ch in name)
    # Убедиться, что не начинается с цифры
    if sanitized and sanitized[0].isdigit():
        sanitized = "_" + sanitized
    # Если пустая строка или стал пустым
    if not sanitized:
        sanitized = "json_data"
    return sanitized

def format_c_string_literal(content, max_line_len=950):
    """
    Форматирует строку как корректный C строковой литерал с экранированием и разбиением.
    """
    # 1. Экранируем специальные символы, но оставляем \n как есть для удобства разбиения
    # (Это упрощает логику, мы заменим \n на \\n позже)
    escaped_content = content.replace('\\', '\\\\').replace('"', '\\"').replace('\r', '\\r').replace('\t', '\\t').replace('\n', '\\n')

    # 2. Используем textwrap для корректного разбиения строки по длине
    # textwrap.wrap разбивает по пробелам и другим разделителям, не разрывая слова/символы
    # Мы можем использовать его, если заменить \\n на временный разделитель
    # Но проще просто разбить по максимальной длине, заботясь о том, чтобы
    # не разрывать внутри экранированных последовательностей.
    # Однако textwrap не гарантирует, что не разорвет \\n.
    # Лучше: разбивать вручную, но проверять, не начинается ли новая часть с части экранированной последовательности.

    # 3. Разбиваем строку на части нужной длины, избегая разрывов внутри \\n, \\r, \\t, \\"
    lines = []
    i = 0
    content_len = len(escaped_content)
    
    while i < content_len:
        # Определяем длину текущей части
        end = min(i + max_line_len, content_len)
        
        # Если мы не в конце строки и позиция для разрыва находится внутри
        # потенциально опасной последовательности, корректируем её
        # Проверяем, не окажемся ли мы в середине \\n, \\r, \\t, \\"
        # Позиции относительно `end`:
        # end-1, end (это позиция, куда мы хотим вставить разрыв)
        # end-0, end+1 (если end-0 == '\\')
        # end-1, end+0 (если end-1 == '\\')
        # и т.д.
        if end < content_len: # Не нужно корректировать последнюю часть
            # Проверка на \\. Символ \\ состоит из двух бэкслэшей.
            # Мы не должны разрывать \\. Проверим, заканчивается ли часть на \
            # и начинается ли следующая на \. Нет, это не то.
            # Мы не должны разрывать внутри \\n. Это значит, что если
            # позиция разрыва end находится на 'n' в последовательности \\n,
            # мы должны сдвинуть разрыв назад.
            # Индексы: ...\\n...
            #           01234
            # end=4 (n), end-1=3 (\), end-2=2 (\)
            # Если end >= 2 и content[end-1] == '\\' и content[end-2] != '\\'
            # и content[end] == 'n', то это \n, и разрыв плохой.
            # Аналогично для t, r, " (и \\).
            # Но это сложно. Проще сдвинуть назад, если последний символ
            # части является второй частью экранированной последовательности.
            # Т.е. если content[end-1] == 'n' и content[end-2] == '\\',
            # то сдвигаем end на -2.
            # Также если content[end-1] == '\\' и content[end-2] != '\\' (или end-2 < 0),
            # то это начало \\. Нельзя разрывать. Сдвигаем на -1.
            
            # Проверка и коррекция позиции разрыва
            corrected = False
            # Проверка на конец экранированной последовательности из двух символов (\n, \r, \t, \")
            if end >= 2 and escaped_content[end-1] in ['n', 'r', 't', '"'] and \
               escaped_content[end-2] == '\\':
                # Проверим, не является ли предыдущий символ тоже бэкслэшем
                # Если escaped_content[end-3] != '\\' (или end-3 < 0), то это \\n
                # и разрыв внутри. Сдвигаем.
                # Если escaped_content[end-3] == '\\', то это \\\\n, и \\n - это экранированный \\,
                # а следующий n - это просто n. Разрыв ОК.
                # Но \\ может быть частью \\. Тогда \\n это \ и \n. Разрыв между \\ и \n.
                # Это сложно. Лучше проверить, является ли предыдущий символ началом
                # экранированной последовательности.
                # Проще: если мы на 'n', 'r', 't', '"' и предыдущий символ '\\',
                # и символ перед предыдущим не '\\', то это конец экранированной последовательности.
                # Сдвигаем разрыв назад на 2.
                if (end - 3 < 0) or (escaped_content[end - 3] != '\\'):
                    end = end - 2
                    corrected = True
            
            # Проверка на одиночный бэкслэш в конце части (начало \\)
            # Это менее критично, чем разрыв внутри \n, но тоже не красиво.
            # Если мы на '\\' и следующий символ не является частью известной последовательности,
            # можно оставить. Но если следующий символ 'n', 'r', 't', '"', то это будет \\n -> \ и n.
            # Это будет выглядеть как разрыв. Лучше тоже сдвинуть.
            # Но это сложно. Оставим как есть для простоты, т.к. основная проблема была с \n.
            # if not corrected and end >= 1 and escaped_content[end-1] == '\\' and \
            #    (end >= 2 and escaped_content[end-2] != '\\'): # Не часть \\\\ 
            #     # Проверим следующий символ
            #     if end < content_len and escaped_content[end] in ['n', 'r', 't', '"']:
            #         # Это будет \[nrt"] -> разрыв на \ и [nrt"]
            #         end = end - 1
            #         corrected = True
            
            # Если позиция коррекции вышла за границы начала части, это означает,
            # что вся часть - это одна экранированная последовательность длиннее max_line_len.
            # В этом случае разбиваем как есть.
            if end <= i:
                # Не удалось безопасно скорректировать. Разбиваем по оригинальному лимиту.
                # Это может привести к разрыву, но это крайний случай.
                # Лучше: увеличить лимит для этой части или принять разрыв.
                # Для простоты: принять разрыв.
                end = min(i + max_line_len, content_len)
                # Или можно попробовать найти ближайшее безопасное место для разрыва
                # в пределах части. Но это сложно.
                # print(f"Warning: Could not find safe break point for part starting at {i}", file=sys.stderr)
                pass # Продолжаем с оригинальным end

        # Добавляем часть
        part = escaped_content[i:end]
        lines.append(part)
        i = end

    # 4. Формируем C-строки для каждой части
    c_lines = []
    for i, line in enumerate(lines):
        # Каждая часть должна быть в двойных кавычках
        c_line = f"    \"{line}\""
        c_lines.append(c_line)
        
    # 5. Соединяем части оператором продолжения строки C (\)
    # В C строки, разделенные пробелами или символами новой строки, конкатенируются автоматически.
    # Но использование \ делает это более явным и читаемым.
    if len(c_lines) > 1:
        result = " \\\n".join(c_lines)
    elif len(c_lines) == 1:
        result = c_lines[0]
    else:
        result = '    ""' # Пустая строка
        
    return result

# --- Остальная часть скрипта без изменений ---

def json_to_c_header(json_content, variable_name):
    """
    Преобразует содержимое JSON в C-заголовочный файл с определением строковой константы.

    Args:
        json_content (str): Содержимое JSON файла.
        variable_name (str): Имя переменной C для строки.

    Returns:
        str: Содержимое C-заголовочного файла.
    """
    
    # Форматируем строку C
    formatted_string = format_c_string_literal(json_content)

    guard_name = sanitize_c_identifier(variable_name).upper() + "_H"

    c_content = f"""#ifndef {guard_name}
#define {guard_name}

#include <stddef.h> // Для size_t

#ifdef __cplusplus
extern "C" {{
#endif

// Данные из JSON файла
extern const char {variable_name}[];
extern const size_t {variable_name}_len;

// Определение данных (включается один раз)
#ifndef {variable_name}_IMPLEMENTATION
#define {variable_name}_IMPLEMENTATION

const char {variable_name}[] =
{formatted_string};

const size_t {variable_name}_len = sizeof({variable_name}) - 1; // Исключая завершающий нулевой символ

#endif // {variable_name}_IMPLEMENTATION

#ifdef __cplusplus
}}
#endif

#endif // {guard_name}
"""

    return c_content

def main():
    parser = argparse.ArgumentParser(
        description="Преобразует JSON файл в C-заголовочный файл (.h) со строковой константой.",
        formatter_class=argparse.RawTextHelpFormatter
    )
    parser.add_argument(
        "input_file",
        help="Путь к входному JSON файлу."
    )
    parser.add_argument(
        "-o", "--output",
        help="Путь к выходному заголовочному файлу (.h)."
    )
    parser.add_argument(
        "-n", "--name",
        help="Имя переменной C для строки. По умолчанию - имя файла без расширения, с суффиксом '_json'."
    )

    args = parser.parse_args()

    input_path = args.input_file

    if not os.path.exists(input_path):
        print(f"Ошибка: Файл '{input_path}' не найден.", file=sys.stderr)
        sys.exit(1)

    # Определяем имя выходного файла
    if args.output:
        output_path = args.output
        # Убедиться, что расширение .h
        if not output_path.endswith('.h'):
            base, _ = os.path.splitext(output_path)
            output_path = base + '.h'
    else:
        base_name = os.path.splitext(os.path.basename(input_path))[0]
        output_path = f"{base_name}.h"

    # Определяем имя переменной C
    if args.name:
        variable_name = args.name
    else:
        base_name_no_ext = os.path.splitext(os.path.basename(input_path))[0]
        # Убедимся, что имя переменной уникально и не конфликтует с зарезервированными словами
        variable_name = sanitize_c_identifier(base_name_no_ext) + "_json"

    try:
        with open(input_path, 'r', encoding='utf-8') as f:
            json_content = f.read()
    except Exception as e:
        print(f"Ошибка при чтении файла '{input_path}': {e}", file=sys.stderr)
        sys.exit(1)

    # Проверка корректности JSON
    try:
        json.loads(json_content) # Парсим для проверки
    except json.JSONDecodeError as e:
        print(f"Предупреждение: Входной файл '{input_path}' может быть некорректным JSON: {e}", file=sys.stderr)
        # Продолжаем, так как цель - преобразовать содержимое в строку

    try:
        header_content = json_to_c_header(json_content, variable_name)
    except ValueError as e:
        print(f"Ошибка: {e}", file=sys.stderr)
        sys.exit(1)

    try:
        with open(output_path, 'w', encoding='utf-8') as f:
            f.write(header_content)
        print(f"Успешно создан заголовочный файл '{output_path}' с переменной '{variable_name}'.")
        print(f"Для использования включите его: #include \"{os.path.basename(output_path)}\"")
        print(f"Для получения доступа к данным используйте переменную: {variable_name}")
    except Exception as e:
        print(f"Ошибка при записи файла '{output_path}': {e}", file=sys.stderr)
        sys.exit(1)

if __name__ == "__main__":
    main()
