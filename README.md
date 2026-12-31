# The ExprOpt Library

is used to optimise the sets of expressions (data pass only) by using external synthesis tools. It also returns metadata like delay, power and area for the mapped data object.

## Things to be Aware of

 - abc does not consider wiring RC during mapping and metadata extraction, the metadata is from the used cells only
 - abc and therefore yosys can not handle cells with more than one output like fulladder and therefore will ignore them during mapping

## Install
To use it, make sure you have act properly installed and $ACT_HOME is pointing to your install.

Use:
```
./build.sh
```

## Dependencies

This library is an addon for the ACT language and core tools (https://github.com/asyncvlsi/act), so they need to be installed, and the tool can not be built without them.

The library runs `v2act` to read the mapped verilog back into ACT, so it has
to be on your `$PATH` at runtime.

The library has been parameterized so that it picks up any logic synthesis
tool for which the appropriate shared object modules have been installed on
your system. We provide these modules for abc, yosys and genus. The yosys
and genus modules require that the corresponding tool is installed on your
system; genus additionally runs Conformal (`lec`) unless
`synth.expropt.skip_verification` is set.

## Synthesis profiles

Each engine is driven by a profile: a script in
`$ACT_HOME/conf/<tech>/expropt_profiles/<engine>_<profile>.script`. Every
engine provides three — `default`, `area` and `performance` — selected with
`synth.expropt.profile` in `expropt.conf`. If it is unset, `default` is
used. There is no command-line flag for it.

Everything a script needs comes from one table, `cfg_vars[]` in
`expr_profile.cc` — the single place in the code that knows about any
configuration setting. Add a row there to make a new setting visible to
every engine.

How a script receives those values depends on what its language can do:

 - **genus** reads a tcl file of `set NAME {value}` lines, written per
   expression block, and branches on them itself:

   ```tcl
   source $env(EXPROPT_VARS)
   if {$LEF ne ""} { set_db lef_library [list $LEF] }
   ```

   A setting that is unset, or set to `"none"`, arrives as `""` for a
   string and `0` for a number — never omitted — so the script can test it.
   All the conditional logic lives in the script, not in C++.

 - **yosys** gets `@NAME@` placeholders substituted before it runs, because
   a `.ys` script has no variables and no conditionals.

Both paths read the same table, so they cannot disagree.

abc has no profiles: it is driven in-process through libabc and has no
script to parameterize.

The genus profile scripts live in a separate repository,
https://github.com/asyncvlsi/expropt_commercial, and install into the same
directory. The genus engine itself is built here.

## Example and Test Dependencies

For the example to run, you need some library files. They are installed when you install chp2prs from the sdtcore branch (not yet in master) on your system. https://github.com/asyncvlsi/chp2prs

The automated tests use the example program to test the API.

## Documentation

Have a peek at the header file for descriptions of the functions.

## Example Use

Your headers will be installed in `$ACT_HOME/include/act/` (`expropt.h`,
`expr_cache.h`, `expr_info.h`, `expr_profile.h`) and the shared library as
`$ACT_HOME/lib/libexpropt_sh.so`.

The sample config will be installed in the `$ACT_HOME/conf` folder.

If you want to see how to use it, check the folder example, which contains a program that extracts expr out of chp. Use the makefile in the folder to build the example.
