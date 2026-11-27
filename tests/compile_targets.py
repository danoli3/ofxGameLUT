#!/usr/bin/env python3
"""Compile addon translation units against real local oF and target SDK headers.
No linking, context creation, SDK installation or oF modifications. Logs go to /tmp.
"""
import argparse
import pathlib
import shlex
import subprocess
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument('target', choices=['ios', 'emscripten'])
parser.add_argument('--gles', type=int, choices=[2,3], default=3)
parser.add_argument('--example', action='store_true')
parser.add_argument('--of-root', default=str(pathlib.Path(__file__).resolve().parents[3]))
args = parser.parse_args()
repo = pathlib.Path(__file__).resolve().parents[1]
of = pathlib.Path(args.of_root).resolve()
output = pathlib.Path(tempfile.mkdtemp(prefix='ofxGameLUT-' + args.target + '-'))
includes = [of/'libs/openFrameworks'] + sorted(p for p in (of/'libs/openFrameworks').iterdir() if p.is_dir())
# Native target GL headers must take precedence over bundled ANGLE/desktop GL.
for lib in ['glm','json','fmt','tess2','utf8','pugixml','freetype','freeimage','curl','uriparser']:
    includes.append(of/'libs'/lib/'include')
includes += [of/'libs/freetype/include/freetype', repo/'src']
flags = ['-std=c++17','-DGLM_ENABLE_EXPERIMENTAL','-DGLM_FORCE_CTOR_INIT','-Wall','-Wextra']
for path in includes:
    flags += ['-I', str(path)]
if args.target == 'ios':
    sdk = subprocess.check_output(['xcrun','--sdk','iphoneos','--show-sdk-path'],text=True).strip()
    compiler = ['xcrun','--sdk','iphoneos','clang++']
    flags += ['-target','arm64-apple-ios15.0','-isysroot',sdk,'-x','objective-c++','-fobjc-arc']
else:
    compiler = ['em++']
    flags += ['-DOF_WEBGL_VERSION='+str(args.gles-1)]
    if args.gles==3: flags += ['-DUSE_WEBGL2']
    # ofMain's Emscripten video/sound interfaces are part of oF's standard addon.
    for addon in ['ofxEmscripten']:
        base=of/'addons'/addon
        flags += ['-I',str(base/'src')]
flags += ['-DOFX_GAME_LUT_ES_VERSION='+str(args.gles)]
if args.gles==2: flags += ['-DTARGET_FORCE_GLES_2']
if args.example and args.target=='ios':
    for path in (of/'addons/ofxiOS/src').rglob('*'):
        if path.is_dir(): flags += ['-I',str(path)]
    flags += ['-I',str(of/'addons/ofxiOS/src')]
log = pathlib.Path('/tmp/ofxGameLUT-' + args.target + '-es'+str(args.gles)+'-compile.log')
with log.open('w') as stream:
    sources=[repo/'src/ofxGameLUTData.cpp',repo/'src/ofxGameLUT.cpp']
    if args.example:
        sources += [repo/'example_opengles/src/ofApp.cpp',repo/'example_opengles/src'/('main_ios.mm' if args.target=='ios' else 'main.cpp')]
    for source in sources:
        command=compiler+flags+['-c',str(source),'-o',str(output/(source.stem+'.o'))]
        stream.write(shlex.join(command)+'\n'); stream.flush()
        result=subprocess.run(command,stdout=stream,stderr=subprocess.STDOUT)
        if result.returncode:
            print('FAIL',args.target,'see',log); raise SystemExit(result.returncode)
print('PASS compile-only',args.target,'objects:',output,'log:',log)
