#pragma once
#include <stdint.h>
#include <string.h>
// Retained serial lines. Keep the terminal cursor independent of the TFT viewport.
class TerminalScreen
{
    public:
    static constexpr unsigned Width = 50;
    static constexpr unsigned Capacity = 96;

    void reset()
    {
        current = column = 0;
        lines[0][0] = 0;
    }

    void receive(unsigned c)
    {
        if (c == 13)
        column = 0;
        else if (c == 10)
        newline();
        else if (c == 8)
        {
            if (column)
            --column;
        }
        else if (c >= 32 && c < 127)
        {
            if (column == Width)
            {
                column = 0;
                newline();
            }
            char *row = lines[current % Capacity];
            unsigned length = strlen(row);
            if (column >= length)
            {
                memset(row + length, ' ', column - length);
                row[column + 1] = 0;
            }
            row[column++] = c;
        }
    }

    uint32_t last() const
    {
        return current;
    }
    uint32_t first() const
    {
        return current < Capacity ? 0 : current - Capacity + 1;
    }

    uint32_t top(unsigned rows, uint32_t anchor) const
    {
        uint32_t bottom = current >= rows ? current - rows + 1 : 0;
        if (anchor > bottom)
        anchor = bottom;
        return anchor < first() ? first() : anchor;
    }

    const char *line(uint32_t index) const
    {
        return index >= first() && index <= current ? lines[index % Capacity] : "";
    }

    private:
    void newline()
    {
        ++current;
        lines[current % Capacity][0] = 0;
    }
    char lines[Capacity][Width + 1]{
    };
    uint32_t current = 0;
    unsigned column = 0;
};
