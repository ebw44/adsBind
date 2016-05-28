To force the use of Visual Studio 2015.
"%VS140COMNTOOLS%\..\..\VC\vcvarsall.bat" x64
set DISTUTILS_USE_SDK=1
set MSSdk=1

To run the code you need Visual C++ 2015 redistributable packages
https://www.microsoft.com/en-us/download/details.aspx?id=48145