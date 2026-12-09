import pytest
from convert_schedule import clean_text, parse_group_name, parse_week_and_text


def test_clean_text():
    # Проверяем, что лишние пробелы и переносы удаляются
    assert clean_text("  Hello \n World  ") == "Hello World"
    assert clean_text(None) == ""
    assert clean_text("Тест   с    пробелами") == "Тест с пробелами"


def test_parse_group_name():
    # Проверяем извлечение программы и названия группы
    prog, grp = parse_group_name("25 ИСТ-1-1    21")
    assert prog == "25 ИСТ"
    assert grp == "25 ИСТ-1-1"

    prog2, grp2 = parse_group_name("С25 РЭС           28")
    assert prog2 == "С25 РЭС"
    assert grp2 == "С25 РЭС"


def test_parse_week_and_text():
    # Проверяем извлечение меток четности
    week1, text1 = parse_week_and_text("нч. а.4404 Технологии")
    assert week1 == "odd"
    assert text1 == "а.4404 Технологии"

    week2, text2 = parse_week_and_text("чн. а.4404 Технологии")
    assert week2 == "even"
    assert text2 == "а.4404 Технологии"

    week3, text3 = parse_week_and_text("а.4404 Технологии")
    assert week3 == "both"
    assert text3 == "а.4404 Технологии"

    week4, text4 = parse_week_and_text("н.н. а.6412 Иностранный")
    assert week4 == "odd"
    assert text4 == "а.6412 Иностранный"


# Тест на реальном файле
def test_convert_real_file(tmp_path):
    # Проверяем, что скрипт успешно создает JSON из Excel
    import os
    from convert_schedule import convert_excel_to_json

    excel_file = "2_kurs_UMU.xls"
    out_file = tmp_path / "test_output.json"

    if os.path.exists(excel_file):
        convert_excel_to_json(excel_file, str(out_file))
        assert os.path.exists(out_file)

        import json
        with open(out_file, 'r', encoding='utf-8') as f:
            data = json.load(f)

        assert "programs" in data
        assert len(data["programs"]) > 0
        # Проверяем, что нашлась хотя бы одна группа ИСТ
        found = any("ИСТ" in p["name"] for p in data["programs"])
        assert found, "Программа ИСТ не найдена в расписании"