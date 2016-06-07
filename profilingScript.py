'''
Created on Oct 2, 2014

@author: davy.moyon
'''
import os
import cProfile
import pyprof2calltree
import pstats
import re

# the script to run
import variableExplorer
functionName = 'variableExplorer.profile()'

filename = 'variableExplorer'

print 'import finish'
# first call to compile with jit
# eval(functionName)


# filenames construction
hotshotFilename = os.path.join('profiling', filename + '.prof')
profileFilename = os.path.join('profiling', filename + '.profile')
# for the original callgrind file with full path to files we don't want callgrind.
# as a suffix or it gets open by qcachegrind
callgrindOrigFilename = os.path.join('profiling', 'orig_callgrind.' + filename)
callgrindFilename = os.path.join('profiling', 'callgrind.' + filename)

# run the code with profiler
print '#############################################################################'
print '-------------------------- Start profiling ----------------------------------'
print '#############################################################################'
cProfile.run(functionName, profileFilename)
p = pstats.Stats(profileFilename)
print '#############################################################################'
print '-------------------------- Cumulative results -------------------------------'
print '#############################################################################'

p.strip_dirs().sort_stats('cumulative').print_stats(20)
print '#############################################################################'
print '------------------------- Function time results -----------------------------'
print '#############################################################################'
p.strip_dirs().sort_stats('time').print_stats(20)

# convert the cProfile output for qcachegrind
conv = pyprof2calltree.CalltreeConverter(profileFilename)
f = open(callgrindOrigFilename, 'w')
conv.output(f)
# remove the workspace and python path 
f = open(callgrindOrigFilename, 'r')
g = open(callgrindFilename, 'w')
for line in f:
    replaceSite = re.sub(r"C:\\Python27\\lib\\site-packages\\", '', line)
    newline = re.sub(
           r"\\\\TNZFILE01\\home\$\\davym\\My Documents\\devel\\python\\lib\\adsBind\\"
           ,'', replaceSite)
    g.write(newline)
g.close()

print 'Profiling done'


# If we want to do a timeit of the function without the overhead of the profiler
# import timeit
# t = timeit.Timer(functionName,'import pySimu')
# time = t.timeit(number=1)
# print 'Script execution time : ', time