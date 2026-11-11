#ifndef GOS_TAKE
#define GOS_TAKE
#include<fstream>

inline std::vector<std::string> split(const std::string& s, char d = ' ') {
	std::vector<std::string> out;
	size_t start = 0, pos;
	while((pos = s.find(d, start)) != std::string::npos) {
		out.push_back(s.substr(start, pos - start));
		start = pos + 1;
	}
	out.push_back(s.substr(start));
	return out;
}

inline int GOS_Take(GOS_GUI *g, std::string filepath)
{
	std::ifstream check(filepath);
	if(!check) {
		std::cerr << "Error opening file\n";
		return 1; // Err open file
	}
	std::string line;
	int cbrace = 0;
	int qbrace = 0;
	int rbrace = 0;
	while(check >> line) {
		cbrace += std::count(line.begin(), line.end(), '{');
		cbrace -= std::count(line.begin(), line.end(), '}');
		qbrace += std::count(line.begin(), line.end(), '[');
		qbrace -= std::count(line.begin(), line.end(), ']');
		rbrace += std::count(line.begin(), line.end(), '(');
		rbrace -= std::count(line.begin(), line.end(), ')');
	}
	if(cbrace + qbrace + rbrace != 0) {
		std::cerr << "File {" << filepath << "} has irregular brace structure\n";
		return 2; // Err irregular brace
	}
	check.close();
	std::ifstream take(filepath);
	bool in_brace = false;
	while(std::getline(take, line)) {
		if(line.find("GOS_Box") != std::string::npos) {
			GOS_Box *box = new GOS_Box();
			std::string subline;
			while(getline(take, subline) && subline.find('}') == std::string::npos) {
				std::vector<std::string> arg = split(subline);
				if(arg.size() < 2) continue;
				if(arg[0] == "Name") {
					box->Name = arg[1];
				} else if(arg[0] == "Position") {
					auto v = split(arg[1], 'x');
					box->Face.x = stoi(v[0]);
					box->Face.y = stoi(v[1]);
				} else if(arg[0] == "Size") {
					auto v = split(arg[1], 'x');
					box->Face.w = stoi(v[0]);
					box->Face.h = stoi(v[1]);
				} else if(arg[0] == "Color") {
					auto v = split(arg[1], 'x');
					box->Color.r = stoi(v[0]);
					box->Color.g = stoi(v[1]);
					box->Color.b = stoi(v[2]);
					box->Color.a = stoi(v[3]);
				}

			}
			g->AddElement(box);
		}
	}
	return 0; // Success
}

#endif
