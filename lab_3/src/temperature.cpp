#include "temperature.h"

#include <cmath>
#include <locale>
#include <sstream>

using namespace std;

bool parse_temperature(const string& line, double& temperature)
{
    istringstream input(line);
    input.imbue(locale::classic()); 

    if (!(input >> temperature))
    {
        return false;
    }

    return input.peek() == char_traits<char>::eof()
        && isfinite(temperature);
}

