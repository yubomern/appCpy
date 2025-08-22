#include<iostream>
#include<sstream>
#include <fstream>
#include <vector>
#include<cstdlib>




using namespace std ;



void _readfil (const char  * read_file)
{
    

      ofstream fileoupt (read_file) ;
      if(fileoupt.is_open()) {

        fileoupt << "hello   wtest" <<endl ;
        fileoupt.close();
      }

}

int main (int argc , const  char *argv[])
{



    vector<int>  vect = {1,2,3,4,6,7,8};


}