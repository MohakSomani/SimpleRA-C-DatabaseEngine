#ifndef EXECUTOR_H
#define EXECUTOR_H

#include"semanticParser.h"

void executeCommand();

void executeCLEAR();
void executeCROSS();
void executeDISTINCT();
void executeEXPORT();
void executeINDEX();
void executeJOIN();
void executeLIST();
void executeLOAD();
void executePRINT();
void executePROJECTION();
void executeRENAME();
void executeSELECTION();
void executeSORT();

// Source command
void executeSOURCE();

// Matrix operations
void executeLOAD_MATRIX();
void executePRINT_MATRIX();
void executeEXPORT_MATRIX();
void executeROTATE();
void executeCROSSTRANSPOSE();
void executeCHECKANTISYM();

// Order By
void executeORDERBY();

// Group By
void executeGROUPBY();
void executeSEARCH();
void executeINSERT();
void executeUPDATE();
void executeDELETE();
bool evaluateBinOp(int value1, int value2, BinaryOperator binaryOperator);
void printRowCount(int rowCount);

#endif // EXECUTOR_H