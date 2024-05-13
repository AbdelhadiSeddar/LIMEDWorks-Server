#include <stdlib.h>
#include <stdio.h>

int main()
{

  system("wkhtmltopdf --enable-local-file-access file://pdf_test.html pdf_test.pdf"); 
}
