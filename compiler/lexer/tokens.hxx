#pragma once


enum class tokenType {
    IDENTIFIER,

    //awarding
    ASSIGN,     //= 
    PLUSASSIGN, //+=
    MINUSASSIGN,//-=
    MULTIPLYASSIGN,//*=
    DIVIDEASSIGN,  // /=

    //arithmetic
    PLUS,
    MINUS,
    MULTIPLY,
    DIVIDE,
    

    //simile
    EQUAL,      //==
    NOTEQUAL,   //!=
    LESS,       //<
    GREATER,    //>
    LESSEQUAL,  //<=
    GREATEREQUAL,//>=  

    //variables
    INTEGERTYPE,
    FLOATTYPE,
    CHARTYPE,
    BOOLTYPE,
    FNTYPE,
    VOIDTYPE,

    INTEGER_LITERAL,
    FLOAT_LITERAL,
    STRING_LITERAL,
    CHAR_LITERAL,
    
    //conditions
    IF,
    ELSE,

    //cycles
    WHILE,
    FOR,

    //boolean
    TRUE,
    FALSE,
    NULLPTR,

    //logical
    AND,        //&&
    OR,         //||
    NOT,        //!

    //other
    semicolon,   //semicolon — ;
    leftparen,   //leftparen — (
    rightparen,  //rightparen — )
    leftbrace,   //leftbrace — {
    rightbrace,   //rightbrace — }
    invalid,
    Return,     //return
    comma,
    eof,
    scope,      // ::

    //includes and use standard libraries
    //use tk::io 
    //inc "file.tkl"
    //inc "file.tk"
    //this examples
    USE,
    INC,


    //other            14th november 2026
    Const,      //const
    ptr,
    mut,
    ref,
    New,
    Delete        
};
