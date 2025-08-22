#include<string>
#include<cstdlib>
#include <cctype>
#include <algorithm>
#include <iostream>
#include <sstream>
#include<fstream>



using namespace std ;


typedef struct Node Node  ;
typedef struct Data Data  ;



class Main {

    private :
    string src ;
    int count_ ;
    static int _obj;
    int  u;
    public :
    

    Main (string & src){this->src = src ;this->count_ = 0 ; this->_obj = 0 ;}
    int countWord  (string &src){

    auto app_ = [](unsigned char c) {return !isspace(c) ;};
    src.erase(src.begin() , find_if(src.begin() , src.end() , app_));
    
    src.erase(find_if(src.rbegin() ,src.rend(),app_ ).base() ,src.end());

    istringstream is_ (src) ;

    string token ;

    while(getline(is_ , token,' ')){

        if(!token.empty()){
            this->count_ ++ ;
        }
    }
     return this->count_  ;





    }

};