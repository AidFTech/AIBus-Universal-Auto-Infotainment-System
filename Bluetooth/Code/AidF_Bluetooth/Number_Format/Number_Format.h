#include <string>
#include <vector>

using namespace std;

#ifndef number_format_h
#define number_format_h

//Recognized number format.
struct NumberFormat {
	string country_code = "";
	vector<string> formats;
};

#endif