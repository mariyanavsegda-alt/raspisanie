import json
import logging
import sys
import re
from typing import Dict, List, Any, Tuple
import xlrd

# Настройка логирования
logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s [%(levelname)s] %(message)s",
    handlers=[logging.StreamHandler(sys.stdout)]
)
logger = logging.getLogger(__name__)

# Маппинг дней недели (с учетом пробелов в исходном файле)
DAYS_MAP = {
    "понедельник": "Понедельник",
    "вторник": "Вторник",
    "среда": "Среда",
    "четверг": "Четверг",
    "пятница": "Пятница",
    "суббота": "Суббота"
}

TIME_MAP = {
    1: "8:00",
    2: "9:45",
    3: "11:35",
    4: "13:40",
    5: "15:25",
    6: "17:10"
}


def clean_text(text: Any) -> str:
    """Очищает строку от лишних пробелов и переносов строк."""
    if text is None:
        return ""
    text = str(text).replace('\n', ' ').replace('\r', ' ')
    return re.sub(r'\s+', ' ', text).strip()


def parse_group_name(raw_name: str) -> Tuple[str, str]:
    """
    Разделяет строку '25 ИСТ-1-1 21' на программу и группу.
    Возвращает кортеж (название программы, название группы).
    """
    name_parts = raw_name.split()
    if name_parts and name_parts[-1].isdigit():
        group_name = " ".join(name_parts[:-1])
    else:
        group_name = raw_name

    program = group_name.split('-')[0]
    return program, group_name


def parse_week_and_text(text: str) -> Tuple[str, str]:
    """
    Извлекает метку четности из начала строки и возвращает (week, clean_text).
    """
    text_lower = text.lower()
    week = "both"

    if re.match(r'^(нч\.?|н\.н\.?)', text_lower):
        week = "odd"
        text = re.sub(r'^(нч\.?|н\.н\.?)\s*', '', text, flags=re.IGNORECASE)
    elif re.match(r'^(чн\.?|ч\.н\.?)', text_lower):
        week = "even"
        text = re.sub(r'^(чн\.?|ч\.н\.?)\s*', '', text, flags=re.IGNORECASE)

    return week, text.strip()


def parse_sheet_xlrd(sheet) -> List[Dict[str, Any]]:
    """Парсит лист из xlrd."""
    programs = {}
    group_row_idx = -1
    group_cols = {}

    # Ищем строку с названиями групп
    for row_idx in range(min(15, sheet.nrows)):
        for col_idx in range(min(10, sheet.ncols)):
            val = clean_text(sheet.cell_value(row_idx, col_idx))
            if "ИСТ" in val or "РЭС" in val or "ИВТ" in val or "ПМ" in val:
                group_row_idx = row_idx
                break
        if group_row_idx != -1:
            break

    if group_row_idx == -1:
        return []

    # Запоминаем колонки групп
    for col_idx in range(sheet.ncols):
        val = clean_text(sheet.cell_value(group_row_idx, col_idx))
        if val and not val.startswith("3 сем"):
            prog, grp = parse_group_name(val)
            group_cols[col_idx] = (prog, grp)
            if prog not in programs:
                programs[prog] = {"name": prog, "groups": {}}
            if grp not in programs[prog]["groups"]:
                programs[prog]["groups"][grp] = {"name": grp, "days": {}}

    # Заголовок группы объединяет несколько столбцов; пары могут стоять в любом
    # из них, поэтому все столбцы объединённой ячейки относим к этой группе.
    for rlo, rhi, clo, chi in getattr(sheet, "merged_cells", []):
        if rlo == group_row_idx and clo in group_cols:
            for extra_col in range(clo + 1, chi):
                group_cols.setdefault(extra_col, group_cols[clo])

    # Общие занятия (лекции потока) записаны одной объединённой ячейкой на
    # несколько групп: текст хранится только в её левом верхнем углу. Для
    # остальных ячеек объединения запоминаем, откуда брать текст.
    merged_origin = {}
    for rlo, rhi, clo, chi in getattr(sheet, "merged_cells", []):
        if rlo <= group_row_idx:
            continue
        for rr in range(rlo, rhi):
            for cc in range(clo, chi):
                if (rr, cc) != (rlo, clo):
                    merged_origin[(rr, cc)] = (rlo, clo)

    current_day = None
    current_pair = 0

    for row_idx in range(group_row_idx + 1, sheet.nrows):
        row_values = [clean_text(sheet.cell_value(row_idx, c)) for c in range(sheet.ncols)]

        # Ищем день недели
        for col_idx in range(min(4, sheet.ncols)):
            val = row_values[col_idx].lower().replace(" ", "")
            for day_key, day_name in DAYS_MAP.items():
                if day_key in val:
                    current_day = day_name
                    break

        # Ищем номер пары
        pair_val = next(
            (v.lower() for v in row_values[:4] if "пара" in v.lower()), "")
        if "пара" in pair_val:
            try:
                current_pair = int(re.search(r'\d+', pair_val).group())
            except (AttributeError, ValueError):
                pass

        if "пара" in pair_val and current_pair == 1:
            for look in range(1, 3):
                if row_idx + look >= sheet.nrows:
                    break
                for col_idx in range(min(4, sheet.ncols)):
                    val = clean_text(
                        sheet.cell_value(row_idx + look, col_idx)
                    ).lower().replace(" ", "")
                    for day_key, day_name in DAYS_MAP.items():
                        if day_key in val:
                            current_day = day_name

        if current_day and current_pair > 0:
            for col_idx, (prog, grp) in group_cols.items():
                if col_idx >= sheet.ncols:
                    continue

                src_row, src_col = merged_origin.get(
                    (row_idx, col_idx), (row_idx, col_idx))
                cell_text = clean_text(sheet.cell_value(src_row, src_col))

                # Пропускаем пустые ячейки и время
                if not cell_text or re.match(r'^\d+\.\d+$', cell_text):
                    continue

                week, clean_cell_text = parse_week_and_text(cell_text)
                pair_end = current_pair
                if "4 часа" in clean_cell_text.lower() or "4-5" in clean_cell_text.lower():
                    pair_end = current_pair + 1

                lesson = {
                    "pair": current_pair,
                    "pair_end": pair_end,
                    "time": TIME_MAP.get(current_pair, ""),
                    "week": week,
                    "text": clean_cell_text
                }

                day_lessons = programs[prog]["groups"][grp]["days"].setdefault(current_day, [])
                if lesson not in day_lessons:
                    day_lessons.append(lesson)

    result = []
    for prog_data in programs.values():
        groups_list = []
        for grp_data in prog_data["groups"].values():
            for day in grp_data["days"]:
                grp_data["days"][day].sort(key=lambda x: x["pair"])
            groups_list.append(grp_data)
        prog_data["groups"] = groups_list
        result.append(prog_data)

    return result


def convert_excel_to_json(input_path: str, output_path: str) -> None:
    """Основная функция конвертации для xlrd."""
    logger.info(f"Начало конвертации файла: {input_path}")

    try:
        wb = xlrd.open_workbook(input_path, formatting_info=True)
    except Exception as e:
        logger.error(f"Ошибка открытия файла: {e}")
        return

    all_programs = []

    for sheet in wb.sheets():
        logger.info(f"Обработка листа: {sheet.name}")
        try:
            sheet_programs = parse_sheet_xlrd(sheet)
            all_programs.extend(sheet_programs)
        except Exception as e:
            logger.error(f"Ошибка при парсинге листа {sheet.name}: {e}")

    merged_programs = {}
    for prog in all_programs:
        p_name = prog["name"]
        if p_name not in merged_programs:
            merged_programs[p_name] = {"name": p_name, "groups": {}}
        for grp in prog["groups"]:
            merged_programs[p_name]["groups"][grp["name"]] = grp

    final_programs = []
    for p in merged_programs.values():
        p["groups"] = list(p["groups"].values())
        final_programs.append(p)

    output_data = {"programs": final_programs}

    with open(output_path, 'w', encoding='utf-8') as f:
        json.dump(output_data, f, ensure_ascii=False, indent=2)

    logger.info(f"Конвертация завершена. Данные сохранены в {output_path}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        print("Использование: python3 convert_schedule.py <входной_файл.xls> <выходной_файл.json>")
        sys.exit(1)

    convert_excel_to_json(sys.argv[1], sys.argv[2])