#!/usr/bin/env python3
###############################################################################
#                               zerocost.py                                   #
#                                                                             #
# The check that a structure which tells its changes costs nothing when no    #
# one listens, by counts and by code, never by times: it compiles             #
# bench/zerocost.cpp and bench/zerocost_asm.cpp with each compiler (g++ and   #
# clang++ when found) at -O2, counts by callgrind the instructions of one     #
# change of each variant (those of n and 2 n changes, the difference over n), #
# twice for the plain variant (the two counts must be equal), disassembles    #
# the functions of zerocost_asm.cpp by objdump and compares each with its     #
# reference byte by byte, relocations included (a jump or a call by its       #
# target, an instruction of the function or another function, and with no     #
# padding), and prints the table in Markdown; with --show also the code of    #
# each function that differs from its reference; the allocation paths of      #
# Arena and ObjectPool are counted with no clear() and with one per 4096      #
# objects. The counts do not depend on the load of the machine. With --before #
# REV it also builds the two files on the headers of the revision REV of git  #
# (or of a directory holding its include/) and on the present ones, both with #
# ZC_BEFORE (so that the two translation units hold the same code), and       #
# compares the counts of every workload with no observer and the code of      #
# every function, the names of the subject policies left out. REV must have   #
# the subject policies of the grid (feature/manual from a3da60a on). With     #
# --only the workloads named alone (tree for the functions of JoinTree,       #
# graphs for those of the graphs that tell their changes themselves), with    #
# --asm the code alone, with no callgrind, and with --strict the exit status  #
# is 1 when a function that must cost nothing differs from its reference: a   #
# function of every variant but those that count the changes or keep a list   #
# of observers (static-count, dynamic, observable), of JoinTree those of      #
# static-excl but for the operations that tell the Cleared its observer wants #
# (clear, union, multi_remove), and those that pay a test that the semantics  #
# needs (PAYING), as the job checks of the CI runs it.                        #
#                                                                             #
#   python3 bench/zerocost.py [ --cxx g++ clang++ ] [ -n 100000 ]             #
#                             [ --out build-zerocost ] [ --before REV ]       #
#                             [ --only WORK ... ] [ --asm ] [ --strict ]      #
#                             [ --show ]                                      #
###############################################################################

import argparse
import bisect
import difflib
import os
import platform
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname( os.path.dirname( os.path.abspath( __file__ ) ) )
WORKLOADS = [ "array-weight" , "list-weight" , "list-edge" , "key" ,
              "grid-cost" , "oarray" , "relay" , "heap" , "tree-insert" ,
              "tree-overwrite" , "tree-assign" , "arena-make" , "pool-make" ]
LEGACY = [ "plain" , "observable" , "observable-excl" ]
POLICIES = [ "none" , "static-excl" , "static-count" , "dynamic" ]
# the variants of the array of keys, which has no Observable, and of the
# grid, whose plain variant is that with NoObservers and which has no
# observer that excludes its only event
KEY = [ "plain" , "none" , "static-excl" , "static-count" , "dynamic" ]
GRID = [ "plain" , "none" , "static-count" , "dynamic" ]
# the variants of the allocation paths: no clear(), and a clear() per 4096
# objects
ALLOCATION = [ "plain" , "epochs" ]
# the variants of the array as an inner block: the plain vector, an outer
# structure with no observers, one whose static observer wants none of the
# events of the array, one whose dynamic subject declares none of them, one
# whose static observer counts the decreases, one whose dynamic subject has
# nobody attached, and the counting observer on the array alone
RELAY = [ "plain" , "none" , "relay-excl" , "relay-alone" , "relay-count" ,
          "relay-dynamic" , "static-count" ]
# the variants of the heap, whose plain variant has NoObservers
HEAP = [ "plain" , "static-excl" , "static-count" , "dynamic" ]
# the variants of JoinTree, whose variant none is the default policy
TREE = [ "none" , "static-excl" , "static-count" , "dynamic" ]
# the variants whose functions do work when nobody listens (they count the
# changes or walk a list of observers), which --strict leaves out
COUNTING = ( "static_count" , "dynamic" , "observable" )
# the functions that pay a test that the semantics needs, which --strict
# leaves out: the wrapper of a graph whose static observer excludes the
# change tests whether a batch is open (the trail of its rollback, whoever
# listens), and now() with a static observer counts the delivery (a change
# made from on() is told after it)
PAYING = ( "zc_static_excl_array_weight_ref" , "zc_static_excl_list_edge_ref" ,
           "zc_hook_static1" )
# the operations of JoinTree in zerocost_asm.cpp, compared by policy
TREE_OPS = [ "insert" , "remove" , "lookup" , "lower_bound" , "clear" ,
             "range" , "union" , "multi_insert" , "multi_remove" , "assign" ]
TREE_TAGS = [ "static_excl" , "static_count" , "dynamic" ]
# the operations of JoinTree that tell Cleared (to the tree, or to the tree
# whose nodes they take), which the observer of static-excl wants, and which
# --strict leaves out
TREE_CLEARED = [ "clear" , "union" , "multi_remove" ]
# the workloads and the variants with no observer that --before compares
BEFORE = [ ( "array-weight" , "plain" ) , ( "list-weight" , "plain" ) ,
           ( "list-edge" , "plain" ) , ( "key" , "plain" ) ,
           ( "grid-cost" , "plain" ) , ( "heap" , "plain" ) ,
           ( "tree-insert" , "none" ) , ( "tree-overwrite" , "none" ) ,
           ( "arena-make" , "plain" ) , ( "arena-make" , "epochs" ) ,
           ( "pool-make" , "plain" ) , ( "pool-make" , "epochs" ) ]
# the functions of the graphs that tell their changes themselves, with a
# static observer that wants none of them, and their references with
# NoObservers, compared by the demangled names with the policies left out
GRAPHS = [ ( "zc_static_excl_garray_weight" , "zc_flat_array_weight" ) ,
           ( "zc_static_excl_glist_edge" , "zc_flat_list_edge" ) ,
           ( "zc_static_excl_gstatic_weight" , "zc_static_weight" ) ]
# the functions of zerocost_asm.cpp by workload: ( function , reference )
ASM = {
    "array-weight": [
        ( "zc_none_array_weight" , "zc_plain_array_weight" ) ,
        ( "zc_static_excl_array_weight_ref" , "zc_none_array_weight_ref" ) ,
        ( "zc_static_count_array_weight_ref" , "zc_none_array_weight_ref" ) ,
        ( "zc_dynamic_array_weight_ref" , "zc_none_array_weight_ref" ) ,
        ( "zc_observable_array_weight_ref" , "zc_none_array_weight_ref" ) ] ,
    "list-edge": [
        ( "zc_none_list_edge" , "zc_plain_list_edge" ) ,
        ( "zc_static_excl_list_edge_ref" , "zc_none_list_edge_ref" ) ,
        ( "zc_static_count_list_edge_ref" , "zc_none_list_edge_ref" ) ,
        ( "zc_dynamic_list_edge_ref" , "zc_none_list_edge_ref" ) ,
        ( "zc_observable_list_edge_ref" , "zc_none_list_edge_ref" ) ] ,
    "key": [
        ( "zc_none_key_ref" , "zc_plain_key_ref" ) ,
        ( "zc_static_excl_key_ref" , "zc_plain_key_ref" ) ,
        ( "zc_static_count_key_ref" , "zc_plain_key_ref" ) ,
        ( "zc_dynamic_key_ref" , "zc_plain_key_ref" ) ,
        ( "zc_none_member_ref" , "zc_plain_key_ref" ) ,
        ( "zc_static_excl_member_ref" , "zc_plain_key_ref" ) ] ,
    "grid-cost": [
        ( "zc_static_count_grid_cost_ref" , "zc_none_grid_cost_ref" ) ,
        ( "zc_dynamic_grid_cost_ref" , "zc_none_grid_cost_ref" ) ] ,
    "oarray": [
        ( "zc_none_oarray_ref" , "zc_plain_key_ref" ) ,
        ( "zc_static_excl_oarray_ref" , "zc_plain_key_ref" ) ,
        ( "zc_static_count_oarray_ref" , "zc_plain_key_ref" ) ,
        ( "zc_dynamic_oarray_ref" , "zc_plain_key_ref" ) ] ,
    "relay": [
        ( "zc_relay_none_oarray_ref" , "zc_plain_key_ref" ) ,
        ( "zc_relay_excl_oarray_ref" , "zc_plain_key_ref" ) ,
        ( "zc_relay_alone_oarray_ref" , "zc_plain_key_ref" ) ] ,
    "hook": [
        ( "zc_hook_none" , "zc_hook_plain" ) ,
        ( "zc_hook_static0" , "zc_hook_plain" ) ,
        ( "zc_hook_static1" , "zc_hook_direct" ) ] ,
    "heap": [
        ( "zc_static_excl_heap_decrease" , "zc_heap_decrease" ) ,
        ( "zc_static_excl_heap_pop" , "zc_heap_pop" ) ] ,
    "maps": [
        ( "zc_static_excl_btreemap_insert" , "zc_btreemap_insert" ) ,
        ( "zc_static_excl_btreemap_remove" , "zc_btreemap_remove" ) ,
        ( "zc_static_excl_flathash_insert" , "zc_flathash_insert" ) ,
        ( "zc_static_excl_flathash_remove" , "zc_flathash_remove" ) ] }


def run( cmd , **kw ):
    """Runs cmd, stops on failure."""
    r = subprocess.run( cmd , capture_output = True , text = True , **kw )
    if r.returncode != 0:
        sys.exit( "failed: " + " ".join( cmd ) + "\n" + r.stdout + r.stderr )
    return( r )


def build( cxx , out , policies , include = None , suffix = "" ,
           extra = () ):
    """The program and the object file compiled by cxx, in out, on the
    headers of include (those of the tree by default)."""
    tag = os.path.basename( cxx ) + suffix
    flags = [ "-std=c++20" , "-O2" , "-DNDEBUG" , "-DADS_CONTRACTS=0" ,
              "-I" + ( include or os.path.join( ROOT , "include" ) ) ,
              "-I" + os.path.join( ROOT , "bench" ) ] + list( extra )
    exe = os.path.join( out , "zerocost-" + tag )
    obj = os.path.join( out , "zerocost_asm-" + tag + ".o" )
    run( [ cxx ] + flags + [ os.path.join( ROOT , "bench" , "zerocost.cpp" ) ,
                              "-o" , exe ] )
    # the stack protector, on by default in some distributions, is chosen
    # before the optimization from the locals of a function, and the
    # wrapper built in a function of zerocost_asm.cpp would get a canary
    # that a wrapper living outside the function does not
    run( [ cxx ] + flags + [ "-fno-stack-protector" , "-c" ,
                              os.path.join( ROOT , "bench" ,
                                            "zerocost_asm.cpp" ) ,
                              "-o" , obj ] )
    return( exe , obj )


def collected( exe , work , var , n ):
    """The instructions of a run, by callgrind."""
    r = subprocess.run( [ "valgrind" , "--tool=callgrind" ,
                          "--callgrind-out-file=/dev/null" , exe , work ,
                          var , str( n ) ] , capture_output = True ,
                        text = True )
    if r.returncode != 0:
        return( None )
    m = re.search( r"Collected\s*:\s*(\d+)" , r.stderr )
    return( int( m.group( 1 ) ) if m else None )


def per_change( exe , work , var , n ):
    """The instructions of one change: those of 2 n changes less those of
    n, over n."""
    a = collected( exe , work , var , n )
    b = collected( exe , work , var , 2 * n )
    if a is None or b is None:
        return( None )
    return( ( b - a ) / n )


def functions( obj , demangle = False ):
    """The code of each function of obj: its instructions and its
    relocations, without the addresses; with demangle, by the demangled
    names, normalized by plain(). An instruction is its bytes, but for a
    jump or a call, which is its mnemonic and its target: the index of an
    instruction of the function, or the name of another function, whose
    distance depends on where the two are in the object; the padding (the
    nops, which align the loops by the address of the function) is left
    out."""
    r = run( [ "objdump" , "-d" , "-r" , "-w" ] +
             ( [ "-C" ] if demangle else [] ) + [ obj ] )
    name_of = lambda n: plain( n ) if demangle or n.startswith( "." ) else n
    pad = re.compile( r"^((data16|cs)\s+)*(nop\w*|xchg\s+%ax,%ax|int3)\b" )
    jump = re.compile( r"^(j\w+|call\w*)\s+([0-9a-f]+) "
                       r"<(.+?)(\+0x[0-9a-f]+)?>$" )
    code , name , raw = {} , None , []
    for line in r.stdout.splitlines() + [ "" ]:
        m = re.match( r"^[0-9a-f]+ <(.+)>:$" if demangle else
                      r"^[0-9a-f]+ <([^>]+)>:$" , line )
        if m or not line:
            if name is not None:
                code[ name ] = normalized( raw , name , name_of , pad , jump )
            name , raw = ( name_of( m.group( 1 ) ) , [] ) if m else \
                         ( None , [] )
            continue
        if name is None:
            continue
        m = re.match( r"^\s*[0-9a-f]+:\s+(R_\S+)\s+(.+)$" , line )
        if m and raw:
            raw[ -1 ][ 3 ].append( ( m.group( 1 ) ,
                                     name_of( m.group( 2 ).strip() ) ) )
            continue
        m = re.match( r"^\s*([0-9a-f]+):\t((?:[0-9a-f]{2} )+)\s*(.*)$" ,
                      line )
        if m:
            text , relocs = m.group( 3 ) , []
            # objdump -w writes a relocation on the line of its instruction
            for x in re.findall( r"\t[0-9a-f]+: (R_\S+)\t([^\t]+)" ,
                                 text ):
                relocs.append( ( x[ 0 ] , name_of( x[ 1 ].strip() ) ) )
            text = re.sub( r"\t[0-9a-f]+: R_.*$" , "" , text )
            text = re.sub( r"\s+#.*$" , "" , text ).strip()
            raw.append( [ int( m.group( 1 ) , 16 ) , m.group( 2 ).strip() ,
                          text , relocs ] )
    return( code )


def normalized( raw , name , name_of , pad , jump ):
    """The code of one function from its instructions [ address , bytes ,
    text , relocations ], as functions() describes it."""
    f = { "bytes": [] , "relocs": [] , "count": 0 , "text": [] }
    kept = [ x for x in raw if x[ 2 ] and not pad.match( x[ 2 ] ) ]
    # the index of the first instruction kept at or after each address
    at = [ x[ 0 ] for x in kept ]
    index = lambda a: bisect.bisect_left( at , a )
    for addr , b , text , relocs in kept:
        m = jump.match( text )
        if m and relocs:
            b = "%s %s" % ( m.group( 1 ) , relocs[ 0 ][ 1 ] )
            relocs = relocs[ 1: ]
        elif m and name_of( m.group( 3 ) ) == name:
            b = "%s @%d" % ( m.group( 1 ) , index( int( m.group( 2 ) , 16 ) ) )
        elif m:
            b = "%s %s" % ( m.group( 1 ) ,
                            name_of( m.group( 3 ) + ( m.group( 4 ) or "" ) ) )
        f[ "bytes" ].append( b )
        f[ "text" ].append( text )
        f[ "relocs" ] += relocs
        f[ "count" ] += 1
    return( f )


def plain( name ):
    """A demangled name with the subject policies left out, as in a
    revision with no policy, and with the closing brackets written alike by
    the two forms of the demangler; a name that the demangler leaves
    mangled (e.g., one with a constrained parameter) with the mangled
    policies left out and its substitutions written alike, since their
    numbers move with the policy; a section, the target of a jump to the
    cold part of a function, with no offset, since this depends on where
    the function lies."""
    if name.startswith( "_Z" ):
        name = re.sub( r"NS_11NoObserversE|NS_7DynamicIvEE" , "" , name )
        while True:
            m = re.search( r"NS_6StaticIJN2zc(\d+)" , name )
            if not m:
                break
            e = m.end() + int( m.group( 1 ) )
            name = name[ : m.start() ] + name[ e + len( "EEEE" ) : ]
        return( re.sub( r"S[0-9A-Z]*_" , "S_" , name ) )
    if name.startswith( "." ):
        return( re.sub( r"\+0x[0-9a-f]+$" , "" , name ) )
    name = re.sub( r", ADS::(NoObservers|Static<zc::\w+>|Dynamic<void>)" ,
                   "" , name )
    name = re.sub( r"\s+>" , ">" , name )
    return( name )


def compare( code , f , ref ):
    """The cell of the comparison of the function f with ref."""
    if f not in code or ref not in code:
        return( "-" )
    a , b = code[ f ] , code[ ref ]
    if a[ "bytes" ] == b[ "bytes" ] and a[ "relocs" ] == b[ "relocs" ]:
        return( "identical (%d)" % a[ "count" ] )
    return( "%d vs %d" % ( a[ "count" ] , b[ "count" ] ) )


def counted( f ):
    """Whether f must have the code of its reference, i.e., whether no
    observer of f listens to its change."""
    return( not any( "_%s_" % v in f for v in COUNTING ) )


def show( code , f , ref , tag ):
    """The instructions and the relocations of f and ref side by side, when
    their code differs, for --show."""
    if f not in code or ref not in code:
        return
    a , b = code[ f ] , code[ ref ]
    if a[ "bytes" ] == b[ "bytes" ] and a[ "relocs" ] == b[ "relocs" ]:
        return
    lines = lambda x: [ "%s  %s" % ( y , t ) for y , t in
                        zip( x[ "bytes" ] , x.get( "text" , [] ) ) ] + \
                      [ "reloc %s %s" % r for r in x[ "relocs" ] ]
    print( "\n".join( difflib.unified_diff( lines( b ) , lines( a ) ,
                                            ref + " " + tag ,
                                            f + " " + tag ,
                                            lineterm = "" ) ) )
    print()


def before( rev , out ):
    """The headers of the revision rev, extracted in out, or those of the
    tree in the directory rev, if it is one."""
    if os.path.isdir( os.path.join( rev , "include" ) ):
        return( os.path.join( os.path.abspath( rev ) , "include" ) )
    d = os.path.join( out , "before-" + re.sub( r"[^A-Za-z0-9]" , "_" , rev ) )
    if not os.path.isdir( d ):
        os.makedirs( d )
        p = subprocess.Popen( [ "git" , "-C" , ROOT , "archive" , rev ,
                                "include" ] , stdout = subprocess.PIPE )
        subprocess.run( [ "tar" , "-x" , "-C" , d ] , stdin = p.stdout ,
                        check = True )
        p.wait()
    return( os.path.join( d , "include" ) )


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument( "--cxx" , nargs = "+" ,
                     default = [ c for c in ( "g++" , "clang++" )
                                 if shutil.which( c ) ] )
    ap.add_argument( "-n" , type = int , default = 100000 )
    ap.add_argument( "--out" , default = os.path.join( ROOT ,
                                                       "build-zerocost" ) )
    ap.add_argument( "--before" , default = None )
    ap.add_argument( "--only" , nargs = "+" , default = None )
    ap.add_argument( "--asm" , action = "store_true" )
    ap.add_argument( "--strict" , action = "store_true" )
    ap.add_argument( "--show" , action = "store_true" )
    a = ap.parse_args()
    os.makedirs( a.out , exist_ok = True )
    policies = os.path.exists( os.path.join( ROOT , "include" , "ADS" ,
                                             "Modification.h" ) )
    built = { c: build( c , a.out , policies ) for c in a.cxx }
    tags = [ os.path.basename( c ) for c in a.cxx ]

    model = platform.machine()
    if os.path.exists( "/proc/cpuinfo" ):
        for line in open( "/proc/cpuinfo" ):
            if line.startswith( "model name" ):
                model = line.split( ":" , 1 )[ 1 ].strip()
                break
    print( "- machine: %s" % model )
    for c in a.cxx:
        print( "- %s: %s" % ( os.path.basename( c ) ,
                              run( [ c , "--version" ] ).stdout.splitlines()[
                                  0 ] ) )
    if not a.asm:
        print( "- %s" % run( [ "valgrind" , "--version" ] ).stdout.strip() )
        print( "- instructions of one change, (I(2n) - I(n)) / n, n = %d" %
               a.n )
    print()
    if not a.asm:
        counts( a , built , tags , policies )
    differ = code( a , built , tags , policies )
    if a.before:
        against( a , tags )
    if a.strict and differ:
        sys.exit( "differing code: " + ", ".join( differ ) )


def counts( a , built , tags , policies ):
    """The table of the instructions of one change of each variant."""
    print( "| workload | variant | " +
           " | ".join( "Ir/change " + t for t in tags ) + " |" )
    print( "|---|---|" + "---|" * len( tags ) )
    for work in WORKLOADS:
        if a.only and work not in a.only:
            continue
        if work in ( "key" , "grid-cost" , "oarray" , "relay" ) or \
           work.startswith( "tree-" ):
            if not policies:
                continue
            variants = GRID if work == "grid-cost" else \
                       TREE if work.startswith( "tree-" ) else \
                       RELAY if work == "relay" else KEY
        elif work in ( "arena-make" , "pool-make" ):
            variants = ALLOCATION
        elif work == "heap":
            variants = HEAP if policies else [ "plain" ]
        else:
            variants = LEGACY + ( POLICIES if policies else [] )
        for var in variants:
            cells = []
            for c in a.cxx:
                x = per_change( built[ c ][ 0 ] , work , var , a.n )
                cells.append( "-" if x is None else "%.2f" % x )
            print( "| %s | %s | %s |" % ( work , var , " | ".join( cells ) ) )
        # the A/A row: the plain variant counted twice, equal counts
        cells = []
        first = variants[ 0 ]
        for c in a.cxx:
            x = collected( built[ c ][ 0 ] , work , first , a.n )
            y = collected( built[ c ][ 0 ] , work , first , a.n )
            cells.append( "equal" if x == y else "%d vs %d" % ( x , y ) )
        print( "| %s | A/A (%s twice) | %s |" % ( work , first ,
                                                  " | ".join( cells ) ) )
    print()


def code( a , built , tags , policies ):
    """The table of the code of each function against its reference; the
    functions whose code differs, for --strict."""
    differ , shown = [] , []
    print( "| workload | function | reference | " +
           " | ".join( "code " + t for t in tags ) + " |" )
    print( "|---|---|---|" + "---|" * len( tags ) )
    codes = { c: functions( built[ c ][ 1 ] ) for c in a.cxx }
    for work , pairs in ASM.items():
        if a.only and work not in a.only:
            continue
        for f , ref in pairs:
            if not policies and f != "zc_observable_array_weight_ref" \
               and f != "zc_observable_list_edge_ref":
                continue
            cells = [ compare( codes[ c ] , f , ref ) for c in a.cxx ]
            shown += [ ( codes[ c ] , f , ref , os.path.basename( c ) )
                       for c in a.cxx ] if a.show and counted( f ) else []
            differ += [ "%s (%s)" % ( f , os.path.basename( c ) )
                        for c , x in zip( a.cxx , cells )
                        if not x.startswith( "identical" ) and
                        not any( "_%s_" % v in f for v in COUNTING ) and
                        f not in PAYING ]
            print( "| %s | %s | %s | %s |" % ( work , f , ref ,
                                               " | ".join( cells ) ) )
    if policies and not ( a.only and "graphs" not in a.only ):
        # the graphs by policy, the names of the policies left out
        graphs = { c: functions( built[ c ][ 1 ] , True ) for c in a.cxx }
        for f , ref in GRAPHS:
            cells = [ compare( graphs[ c ] , f , ref ) for c in a.cxx ]
            shown += [ ( graphs[ c ] , f , ref , os.path.basename( c ) )
                       for c in a.cxx ] if a.show and counted( f ) else []
            differ += [ "%s (%s)" % ( f , os.path.basename( c ) )
                        for c , x in zip( a.cxx , cells )
                        if not x.startswith( "identical" ) and
                        not x.startswith( "-" ) ]
            print( "| graphs | %s | %s | %s |" % ( f , ref ,
                                                   " | ".join( cells ) ) )
    if policies and not ( a.only and "tree" not in a.only ):
        # JoinTree by policy, the names of the policies left out
        trees = { c: functions( built[ c ][ 1 ] , True ) for c in a.cxx }
        for t in TREE_TAGS:
            for op in TREE_OPS:
                f , ref = "zc_%s_tree_%s" % ( t , op ) , \
                          "zc_none_tree_%s" % op
                cells = [ compare( trees[ c ] , f , ref ) for c in a.cxx ]
                shown += [ ( trees[ c ] , f , ref , os.path.basename( c ) )
                           for c in a.cxx ] if a.show and counted( f ) else []
                if t == "static_excl" and op not in TREE_CLEARED:
                    differ += [ "%s (%s)" % ( f , os.path.basename( c ) )
                                for c , x in zip( a.cxx , cells )
                                if not x.startswith( "identical" ) ]
                print( "| tree | %s | %s | %s |" % ( f , ref ,
                                                     " | ".join( cells ) ) )
    if shown:
        print()
    for x in shown:
        show( *x )
    return( differ )


def against( a , tags ):
    """The counts of the workloads with no observer and the code of every
    function on the headers of the revision a.before and on the present
    ones, both compiled with ZC_BEFORE."""
    inc = before( a.before , a.out )
    old = { c: build( c , a.out , True , inc , "-before" ,
                      [ "-DZC_BEFORE" ] ) for c in a.cxx }
    new = { c: build( c , a.out , True , None , "-now" , [ "-DZC_BEFORE" ] )
            for c in a.cxx }
    print()
    print( "| workload | variant | " +
           " | ".join( "Ir/change %s, %s / now" % ( t , a.before )
                       for t in tags ) + " |" )
    print( "|---|---|" + "---|" * len( tags ) )
    for work , var in BEFORE:
        cells = []
        for c in a.cxx:
            x = per_change( old[ c ][ 0 ] , work , var , a.n )
            y = per_change( new[ c ][ 0 ] , work , var , a.n )
            cells.append( "-" if x is None or y is None else
                          "%.2f / %.2f" % ( x , y ) )
        print( "| %s | %s | %s |" % ( work , var , " | ".join( cells ) ) )
    print()
    print( "| compiler | functions | identical | differing |" )
    print( "|---|---|---|---|" )
    for c in a.cxx:
        x = functions( old[ c ][ 1 ] , True )
        y = functions( new[ c ][ 1 ] , True )
        both = sorted( n for n in x if n in y )
        diff = [ "%s (%d now, %d before)" % ( n , y[ n ][ "count" ] ,
                                              x[ n ][ "count" ] )
                 for n in both if ( x[ n ][ "bytes" ] , x[ n ][ "relocs" ] )
                 != ( y[ n ][ "bytes" ] , y[ n ][ "relocs" ] ) ]
        print( "| %s | %d | %d | %s |" % ( os.path.basename( c ) ,
                                           len( both ) ,
                                           len( both ) - len( diff ) ,
                                           ", ".join( diff ) or "none" ) )

if __name__ == "__main__":
    main()
