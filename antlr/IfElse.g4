grammar IfElse;

program
    : ifStatement EOF
    ;

ifStatement
    : 'if' '(' condition ')' block 'else' block
    ;

block
    : '{' action '}'
    ;

action
    : ID '=' expression ';'
    | 'cout' '<<' STRING ';'
    ;

condition
    : conjunction ('||' conjunction)*
    ;

conjunction
    : comparison ('&&' comparison)*
    ;

comparison
    : expression comparisonOp expression
    ;

comparisonOp
    : '>' | '<' | '>=' | '<=' | '==' | '!='
    ;

expression
    : term (('+' | '-') term)*
    ;

term
    : operand (('*' | '/' | '%') operand)*
    ;

operand
    : ID | NUMBER | '(' expression ')'
    ;

RESERVED
    : 'alignas' | 'alignof' | 'and' | 'and_eq' | 'asm' | 'auto'
    | 'bitand' | 'bitor' | 'bool' | 'break' | 'case' | 'catch'
    | 'char' | 'char16_t' | 'char32_t' | 'class' | 'compl' | 'const'
    | 'constexpr' | 'const_cast' | 'continue' | 'decltype' | 'default'
    | 'delete' | 'do' | 'double' | 'dynamic_cast' | 'enum' | 'explicit'
    | 'export' | 'extern' | 'false' | 'float' | 'for' | 'friend'
    | 'goto' | 'inline' | 'int' | 'long' | 'mutable' | 'namespace'
    | 'new' | 'noexcept' | 'not' | 'not_eq' | 'nullptr' | 'operator'
    | 'or' | 'or_eq' | 'private' | 'protected' | 'public' | 'register'
    | 'reinterpret_cast' | 'return' | 'short' | 'signed' | 'sizeof'
    | 'static' | 'static_assert' | 'static_cast' | 'struct' | 'switch'
    | 'template' | 'this' | 'thread_local' | 'throw' | 'true' | 'try'
    | 'typedef' | 'typeid' | 'typename' | 'union' | 'unsigned' | 'using'
    | 'virtual' | 'void' | 'volatile' | 'wchar_t' | 'while' | 'xor' | 'xor_eq'
    ;

ID             : [A-Za-z_] [A-Za-z_0-9]* ;
NUMBER         : [0-9]+ ;
STRING         : '"' [A-Za-z_0-9А-Яа-яЁё .,!?:+=()\-]* '"' ;
WS             : [ \t\r\n]+ -> skip ;

INVALID_NUMBER : [0-9]+ [A-Za-z_] [A-Za-z_0-9]* ;
INVALID_STRING : '"' ~["\r\n]* '"'? ;
INVALID_CHAR   : . ;
