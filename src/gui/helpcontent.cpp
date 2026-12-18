#include "helpcontent.h"

#include <QCoreApplication>

namespace {
    QString htmlDocument(const QString &heading, const QString &body)
    {
        return QStringLiteral("<html><head><meta charset='utf-8'></head><body>"
                            "<h2>%1</h2>%2</body></html>")
            .arg(heading.toHtmlEscaped(), body);
    }
}

namespace HelpContent {
    const std::array<TextSectionInfo, 7> &sections()
    {
        static const std::array<TextSectionInfo, 7> catalog{{
            {TextSection::Task, QStringLiteral("Постановка задачи")},
            {TextSection::Grammar, QStringLiteral("Грамматика")},
            {TextSection::GrammarClassification, QStringLiteral("Классификация грамматики")},
            {TextSection::AnalysisMethod, QStringLiteral("Метод анализа")},
            {TextSection::Example, QStringLiteral("Тестовый пример")},
            {TextSection::Bibliography, QStringLiteral("Список литературы")},
            {TextSection::SourceCode, QStringLiteral("Исходный код программы")},
        }};

        return catalog;
    }

    QString sectionTitle(TextSection section)
    {
        for (const auto &entry : sections()) {
            if (entry.id == section) {
                return entry.title;
            }
        }
        return {};
    }

    QString sectionHtml(TextSection section)
    {
        QString body;
        switch (section) {
        case TextSection::Task:
            body = QStringLiteral("<p>Разработать синтаксический анализатор для конструкции "
                                  "<code>if (условие) { действие; } else { действие; }</code> "
                                  "языка C/C++.</p><p>Обе ветви обязательны. В каждом блоке допускается "
                                  "одно присваивание или вывод строкового литерала через <code>cout</code>.</p>");
            break;

        case TextSection::Grammar: {
            const QString grammar = QStringLiteral(R"GRAMMAR(<IF> → if ( <C> ) <B> else <B>
<B> → { <A> }
<A> → id = <E> ; | cout << str ;
<C> → <D> <C1>
<C1> → || <D> <C1> | ε
<D> → <R> <D1>
<D1> → && <R> <D1> | ε
<R> → <E> <OP> <E>
<OP> → > | < | >= | <= | == | !=
<E> → <T> <E1>
<E1> → + <T> <E1> | - <T> <E1> | ε
<T> → <O> <T1>
<T1> → * <O> <T1> | / <O> <T1> | % <O> <T1> | ε
<O> → id | num | ( <E> ))GRAMMAR");
            body = QStringLiteral("<p>Лексер объединяет символы в лексемы. На уровне лексем "
                                  "парсер использует следующие правила.</p><pre>%1</pre>")
                       .arg(grammar.toHtmlEscaped());
            break;
        }
        case TextSection::GrammarClassification:
            body = QStringLiteral("<p>Контекстно-свободная грамматика относится к типу 2 по Хомскому. "
                                  "В левой части каждого правила стоит один нетерминал. После лексического "
                                  "анализа парсер выбирает альтернативу по одной очередной лексеме.</p>");
            break;
        case TextSection::AnalysisMethod:
            body = QStringLiteral("<p>Парсер выполняет рекурсивный спуск от нетерминала IF. "
                                  "Каждому нетерминалу соответствует процедура. Альтернатива "
                                  "выбирается по множеству FIRST.</p>"
                                  "<p>При ошибке применяется метод Айронса (§ 5.5 пособия Шорникова). "
                                  "По оставшимся символам активных правил парсер ищет лексему, с которой "
                                  "можно продолжить разбор. Пропуски и виртуальные вставки отражаются "
                                  "в диагностике. Исходный текст сохраняется.</p>");
            break;

        case TextSection::Example:
            return {};

        case TextSection::Bibliography:
            body = QStringLiteral("<p>Шорников Ю. В. <i>Теория языков программирования: "
                                  "проектирование и реализация</i>. — Новосибирск: Изд-во НГТУ, 2022.</p>");
            break;

        case TextSection::SourceCode:
            body = QStringLiteral("<p>Исходный код интерфейса находится в каталоге "
                                  "<code>src/gui</code>, лексер и парсер — в <code>src/parser</code>, "
                                  "точка входа — <code>src/main.cpp</code>.</p>");
            break;
        }

        return htmlDocument(sectionTitle(section), body);
    }

    QString exampleText()
    {
        return QStringLiteral(
                            "if (a > 0)\n"
                            "{\n"
                            "    x = 1;\n"
                            "}\n"
                            "else\n"
                            "{\n"
                            "    x = 0;\n"
                            "}\n");
    }

    QString userGuideHtml()
    {
        const QString body = QStringLiteral(R"(
            <p>Редактор проверяет синтаксис условного оператора <code>if...else</code>.</p>
            <h3>Файл</h3>
            <p><b>Создать (Ctrl+N)</b> — новый документ;<br>
            <b>Открыть (Ctrl+O)</b> — открыть текстовый файл;<br>
            <b>Сохранить (Ctrl+S)</b> — сохранить документ;<br>
            <b>Сохранить как (Ctrl+Shift+S)</b> — сохранить под новым именем;<br>
            <b>Выход</b> — закрыть редактор.</p>
            <h3>Правка</h3>
            <p>Отменить, повторить, вырезать, копировать, вставить,
            удалить выделенный фрагмент или символ, выделить весь текст.</p>
            <h3>Вид — размер шрифта кода</h3>
            <p>Выберите размер от 6 до 48 пт на панели инструментов.
            Ctrl++ или Ctrl+= увеличивают шрифт, Ctrl+- уменьшает,
            Ctrl+0 возвращает размер 11 пт. Также работает Ctrl + колесо мыши
            над редактором. Размер шрифта не меняет текст файла.</p>
            <h3>Текст</h3>
            <p>Окна сведений о постановке задачи, грамматике, методе анализа,
            примерах и исходном коде. Пункт «Тестовый пример» позволяет
            загрузить демонстрационный текст в редактор.</p>
            <h3>Пуск (F5)</h3>
            <p>Запускает лексический и синтаксический анализ текста в редакторе.
            Щелчок по сообщению об ошибке переводит курсор к указанным строке и столбцу.</p>
            <h3>Дополнительно</h3>
            <p>Перетаскивание одного локального файла в окно открывает его.
            Несохранённые изменения будет предложено сохранить.
            Папки, несколько файлов и удалённые ссылки не принимаются.
            Выделенный текст можно перетаскивать внутри редактора.
            Нижнюю область результатов можно изменять, перетаскивая разделитель.
            Файлы открываются и сохраняются в UTF-8.</p>
        )");

        return htmlDocument(QStringLiteral("Руководство пользователя"), body);
    }

    QString aboutHtml()
    {
        return QStringLiteral("<b>Analyzer %1</b><br><br>"
                              "Редактор с лексическим и синтаксическим анализатором "
                              "конструкции <code>if...else</code> на C++17 и Qt 6 Widgets.")
            .arg(QCoreApplication::applicationVersion().toHtmlEscaped());
    }

}
