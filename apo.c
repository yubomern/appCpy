//==============================================================================
//
// Title:		test
// Purpose:		A short description of the application.
//
// Created on:	21/04/2025 at 10:19:24 by .
// Copyright:	. All Rights Reserved.
//
//==============================================================================

//==============================================================================
// Include files

#include <ansi_c.h>
#include <cvirte.h>		
#include <userint.h>
#include "test.h"
#include "toolbox.h"

#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#define MAX_BUF_STR  1024 << 2
typedef struct Data Data  ;
typedef struct String String ;

struct Data 
{
    /* data */
    int pos ;
    char *result ;
};


struct String {
	
   size_t  len ; 
   int pos  ;
   char *buffer  ;
   char string_data [MAX_BUF_STR];
};
Data  *findpatern(const char *src  , const char *rep);

String *  replaceSubStr (  char * s , char *s1 , char *s2)


{
	
  String  * string  =(String * ) malloc(sizeof(String )) ;
  size_t  slen =  strlen (s) ; 
  size_t  serlen = strlen (s1 ) ;
  size_t replen = strlen( s2 ) ;
  int   i = 0 ;
  Data *data  =(Data * )malloc (sizeof(Data )) ;
  
  if(slen == 0 || serlen == 0 || replen == 0 )
	    return NULL ;
  
  string->buffer = (char * ) malloc (sizeof(char ) * MAX_BUF_STR * slen  ) ;
  strcpy(string->string_data ,"" ); 
  for (; i < slen ; i++) {
	       if (i + serlen <= slen) {
			   strncpy(string->buffer,&s[i] , slen ) ;
	           data = findpatern (string->buffer ,  s1 ) ;
			   string->pos = i ;
			   i += serlen - 1 ;
			        if(data)
				        if(data->result[0] == s1[0] )
			          strcat(string->string_data ,  s2 ) ;
			        else 
						strcat(string->string_data , &s[i] ) ;
			   
		   }else strcat(string->string_data , &s[i] );
   }
   if(strlen(string->string_data )  > 0 ) 
	    strcpy (string->buffer , string->string_data ) ;
   else strcpy(string->buffer , s ) ;
   string->len =strlen(string->string_data ) ;
   
   return string ;
}



Data  *findpatern(const char *src  , const char *rep)
{

    size_t srclen  = strlen(src);
    size_t replen = strlen(rep);
    char *result  ;
    Data *data  =(Data *) malloc(sizeof(Data)) ;
    if(replen == 0 ||  rep ==NULL ||  srclen<=replen || src==NULL)
       return NULL  ;
    result =strstr(src ,rep) ;
    if(result==NULL) return NULL ;
	data->result  = (char * ) malloc(sizeof(char ) * strlen(result ) *MAX_BUF_STR) ;
    strcpy(data->result , result) ;
    data->pos  = result - src ;
    return data;
}




//==============================================================================
// Constants

//==============================================================================
// Types

//==============================================================================
// Static global variables

static int panelHandle = 0;

//==============================================================================
// Static functions

//==============================================================================
// Global variables

//==============================================================================
// Global functions

/// HIFN The main entry-point function.
int main (int argc, char *argv[])
{
	int error = 0;
	
	/* initialize and load resources */
	nullChk (InitCVIRTE (0, argv, 0));
	errChk (panelHandle = LoadPanel (0, "test.uir", PANEL));
	char s1[] =  "hello there" ;
    char p1 [] = "hello " ;
	char s[] = "hello geeks";
    char p[] = "geeks";
	char p2[] =  "abababa";
	char  s11[] = "aba";
	char s2[] = "a";
    String  * str  = replaceSubStr(p2,s11,s2);
	printf("%s %s %d %d  ", str->buffer ,str->string_data,str->pos ,str->len ) ;
    Data  *res = findpatern (s,p);
    puts (res->result);
    printf(" find   pos att  %d"  , res->pos);
    free(res );
	return  1;
	/* display the panel and run the user interface */
	errChk (DisplayPanel (panelHandle));
	errChk (RunUserInterface ());
	

Error:
	/* clean up */
	if (panelHandle > 0)
		DiscardPanel (panelHandle);
	return 0;
}

//==============================================================================
// UI callback function prototypes

/// HIFN Exit when the user dismisses the panel.
int CVICALLBACK panelCB (int panel, int event, void *callbackData,
		int eventData1, int eventData2)
{
	if (event == EVENT_CLOSE)
		QuitUserInterface (0);
	return 0;
}
