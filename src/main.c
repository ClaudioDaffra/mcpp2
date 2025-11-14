#include "../lib/cxx.h"

int mcpp_lib_main(int argc, char **argv);

int main(int argc, char **argv) 
{
	stdioSetUTF8();
	
    return mcpp_lib_main(argc, argv);
}
