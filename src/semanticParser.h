#ifndef SEMANTICPARSER_H
#define SEMANTICPARSER_H

#include"syntacticParser.h"

bool semanticParse();

bool semanticParseCLEAR();
bool semanticParseCROSS();
bool semanticParseDISTINCT();
bool semanticParseEXPORT();
bool semanticParseINDEX();
bool semanticParseJOIN();
bool semanticParseLIST();
bool semanticParseLOAD();
bool semanticParsePRINT();
bool semanticParsePROJECTION();
bool semanticParseRENAME();
bool semanticParseSELECTION();
bool semanticParseSORT();

// Source command
bool semanticParseSOURCE();

// Matrix operations
bool semanticParseLOAD_MATRIX();
bool semanticParsePRINT_MATRIX();
bool semanticParseEXPORT_MATRIX();
bool semanticParseROTATE();
bool semanticParseCROSSTRANSPOSE();
bool semanticParseCHECKANTISYM();

// Order By
bool semanticParseORDERBY();

// Join operation
bool semanticParseJOIN();

// Group By operation
bool semanticParseGROUPBY();

// Indexing commands
bool semanticParseSEARCH();
bool semanticParseINSERT();
bool semanticParseUPDATE();
bool semanticParseDELETE();


#endif // SEMANTICPARSER_H