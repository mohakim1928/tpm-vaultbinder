 0 310 410   //line comment
 1 411 300   
 1 510 400   /* block comment */
 0 400 310   
 3 401 300 + /* block comment on 
 0 410 400 | multiple lines */
 1 400 501   
 0 510 401   /*block comment within line comment */
 1 402 410   
 0 510 410   // /* //line comment within block comment */
 1 410 310   
 1 411 410   // using open-block-comment symbol alone on line comment /*
 1 501 400   
 0 400 400   /* /* nested block comment */ */
 1 402 411   
 1 500 400   DISPLAY "this of line code is a test". 
 1 400 411   DISPLAY "//this line of code is a test".
 0 420 510   DISPLAY "/* this line of code is a test */".
 1 400 410   
 1 510 600   // using close-block-comment symbol alone on line comment */
 1 400 400   
 1 310 411   // /* improperly closed block comment within line comment */ */
 0 401 400   
 3 410 402 + /* 
 0 401 401 | //line comment 0 in block comment
 1 403 511 | //line comment 2 in block comment
 0 501 302 | //line comment 2 in block comment
 1 502 410 | */
 1 410 400   
 2 420 301 + /*
 1 410 412 | block comment text
 1 410 601 | //line comment text
 1 411 412 | /* inner block comment text*/
 0 300 411 | */
 0 400 400   
 0 400 402   DISPLAY "This is a open-block-comment symbol /*".
 1 400 401   DISPLAY "This is close-block-comment a symbol */".
 0 410 400   
 0 510 401   //* line comment plus * looks like open-block-comment
 0 501 400   
 0 401 400   
 1 301 501   DISPLAY "this is a string".
 0 510 400   
 3 400 302 + /*display statement within block comment
 1 401 500 | DISPLAY "this line of code is a test".
 0 301 501 | */
 1 310 510   
 0 400 400   DISPLAY "/* comment //line within block comment within string */".
 0 401 510   
 0 400 400   DISPLAY "//line comment within string".
 0 310 410                                                                           
 1 402 400   /* Improperly closed block comment */ */
 1 400 301   
 0 501 411   DISPLAY "this line of code is a test".
 0 400 400   
 1 411 400   DISPLAY "line comment with leading whitespace". // this is a line comment
 0 501 400   DISPLAY "line without comment leading whitespace".// this is not a line comment
 0 300 402   
 0 501 411   
 0 400 400   
 1 400 410   
 0 420 310   
 1 401 411   
 0 400 400   
 0 310 400   
 1 410 401   
 0 410 400   
 0 400 510   
 0 400 310   
 0 410 501   
 2 400 510   