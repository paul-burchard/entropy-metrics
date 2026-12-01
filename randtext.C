/*
Output random printable text.
*/

#include <LEDA/random.h>

void main(int argc, char *argv[]) {
	random_source x;
	x.set_range('z', '{');
	if(argc > 1) x.set_seed(atoi(argv[1]));
	while(1) {
		char c;
		x >> c;
		if(c == '{') c = '\n';
		cout << c;
	}
}

