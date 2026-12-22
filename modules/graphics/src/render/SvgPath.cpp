// SPDX-License-Identifier: MIT
#include "CNAUI/detail/Numbers.hpp"
#include "CNAUI/detail/render/SvgPath.hpp"

#include <cctype>
#include <charconv>

namespace cnaui::detail
{
    Path2D parseSvgPath(std::string_view data)
    {
        Path2D path;
        std::size_t at = 0;
        bool failed = false;
        const auto skip = [&] {
            while (at < data.size() && (data[at] == ',' || std::isspace(static_cast<unsigned char>(data[at]))))
                ++at;
        };
        const auto number = [&] {
            skip();
            if (at < data.size() && data[at] == '+')
                ++at;
            double value = 0;
            const auto [end, error] = cnaui::detail::fromChars(data.data() + at, data.data() + data.size(), value);
            if (error != std::errc())
                failed = true;
            else
                at = static_cast<std::size_t>(end - data.data());
            return value;
        };
        const auto flag = [&] {
            skip();
            if (at < data.size() && (data[at] == '0' || data[at] == '1'))
                return data[at++] == '1';
            failed = true;
            return false;
        };
        Point2D current, start, control;
        char command = 0, previous = 0;
        while (!failed)
        {
            skip();
            if (at >= data.size())
                break;
            if (std::isalpha(static_cast<unsigned char>(data[at])))
                command = data[at++];
            else if (command == 0 || command == 'Z' || command == 'z')
                break;
            const bool relative = std::islower(static_cast<unsigned char>(command)) != 0;
            const Point2D base = relative ? current : Point2D();
            const auto point = [&] {
                const double x = number(), y = number();
                return base.add(x, y);
            };
            const char kind = static_cast<char>(std::toupper(static_cast<unsigned char>(command)));
            switch (kind)
            {
            case 'M': {
                const Point2D p = point();
                if (failed)
                    break;
                path.moveTo(p.getX(), p.getY());
                current = start = p;
                command = relative ? 'l' : 'L'; // more pairs are lines
                break;
            }
            case 'L':
            case 'H':
            case 'V': {
                Point2D p = current;
                if (kind == 'L')
                    p = point();
                else if (kind == 'H')
                    p = {number() + (relative ? current.getX() : 0), current.getY()};
                else
                    p = {current.getX(), number() + (relative ? current.getY() : 0)};
                if (failed)
                    break;
                path.lineTo(p.getX(), p.getY());
                current = p;
                break;
            }
            case 'C':
            case 'S': {
                const Point2D c1 = kind == 'C' ? point() : previous == 'C' || previous == 'S' ? current * 2 - control : current;
                const Point2D c2 = point(), p = point();
                if (failed)
                    break;
                path.cubicTo(c1.getX(), c1.getY(), c2.getX(), c2.getY(), p.getX(), p.getY());
                control = c2;
                current = p;
                break;
            }
            case 'Q':
            case 'T': {
                const Point2D c = kind == 'Q' ? point() : previous == 'Q' || previous == 'T' ? current * 2 - control : current;
                const Point2D p = point();
                if (failed)
                    break;
                path.quadTo(c.getX(), c.getY(), p.getX(), p.getY());
                control = c;
                current = p;
                break;
            }
            case 'A': {
                const double rx = number(), ry = number(), rotation = number();
                const bool large = flag(), sweep = flag();
                const Point2D p = point();
                if (failed)
                    break;
                path.arcTo(rx, ry, rotation, large, sweep, p.getX(), p.getY());
                current = p;
                break;
            }
            case 'Z':
                path.close();
                current = start;
                break;
            default:
                failed = true;
            }
            previous = kind;
        }
        return path;
    }
}
