#include <regex>
#include <map>
using namespace std;

static vector<string> split(const string &str, char delim){
	vector<string> res;
	size_t current = 0, found;
	while((found = str.find_first_of(delim, current)) != string::npos){
		res.push_back(string(str, current, found - current));
		current = found + 1;
	}
	res.push_back(string(str, current, str.size() - current));
	return res;
}
inline void DeleteSpace(string &buf)
{
    size_t pos;	
    while((pos = buf.find_first_of(" Å@\t")) != string::npos){
        buf.erase(pos, 1);
    }
}
static int SetParams(map<int,int> *m ,const char *str)
{
	if(str==NULL)
		return 0;

	string input=string(str,str+strlen(str));
	DeleteSpace(input);
	const string keypat = "(\\[)[0-9]+(\\])[0-9]+"; 
	regex key_reg(keypat);
	sregex_token_iterator first(begin(input), end(input), key_reg);
	sregex_token_iterator last;

	

	while ( first != last ) {
		vector<string> vec = split(first->str().substr(1),']');
		pair<int,int> p;		
		p.first =stoi(vec[0]);
		p.second =stoi(vec[1]);		
		m->insert(p);
		vec.clear();
		++first;
    }

	
	return 0;
}

