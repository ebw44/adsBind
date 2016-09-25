To force the use of Visual Studio 2015.
"%VS140COMNTOOLS%\..\..\VC\vcvarsall.bat" x64
set DISTUTILS_USE_SDK=1
set MSSdk=1

To compile a debug version
python setup.py build_ext -i --debug & copy ads_d.pyd ads.pyd /Y
python setup.py clean & python setup.py build_ext -i --debug & copy ads_d.pyd ads.pyd /Y

To compile a release version
python setup.py build_ext -i

To run the code you need Visual C++ 2015 redistributable packages
https://www.microsoft.com/en-us/download/details.aspx?id=48145