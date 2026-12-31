/*************************************************************************
 *
 *  expr_profile.h -- synthesis profiles for external expression
 *  optimization
 *
 *  A profile is a pair of template files
 *
 *     <profile_dir>/<engine>_<profile>.script synthesis script
 *     <profile_dir>/<engine>_<profile>.sdc    constraints
 *
 *  An engine that can read a tcl file (genus) sources the variables
 *  written by expr_profile_write_tcl_vars() and branches on them itself.
 *  An engine whose script language has no variables (yosys .ys) instead
 *  gets @NAME@ placeholders (NAME made of A-Z, 0-9, _) filled in by
 *  expr_profile_instantiate() before the tool runs.  Both take their
 *  values from cfg_vars[] in expr_profile.cc, so they cannot disagree.
 *
 *  The profile is selected with the configuration string
 *  synth.expropt.profile; "default" when that is unset.  There is no
 *  command-line flag for it.
 *
 *  The template directory is synth.expropt.profile_dir, by default
 *  $ACT_HOME/conf/$ACT_TECH/expropt_profiles.
 *
 **************************************************************************
 */
#ifndef __ACT_EXPR_PROFILE_H__
#define __ACT_EXPR_PROFILE_H__

#include <string>
#include <map>
#include <set>
#include <vector>

/* Name of the selected profile, or "" if no profile is selected. */
std::string expr_profile_name ();

/* Directory that holds the profile templates. */
std::string expr_profile_dir ();

/* add the global settings from expropt.conf (LIB, LEF, QRC_*, TEMP_*, EFFORT, ...)
 * to vars as template placeholders.  A setting that is unset or "none" gets
 * its neutral value ("" or 0); it is not left out. */
void expr_profile_config_vars (std::map<std::string, std::string> &vars);

/* Register the default for every setting known to expropt.  Call this
 * before anything reads the configuration. */
void expr_profile_init_defaults ();

/* Write every variable to out_file as tcl `set NAME {value}'.  One line
 * for EVERY known setting, not just the ones that are set: an unset
 * string becomes "" and an unset number becomes 0, so a tool script can
 * branch on  if {$LEF ne ""}  and use only the variables it needs.
 * Names in vars override the configuration; that is where the per-block
 * values (VIN, VOUT, TOP, report paths) go. */
bool expr_profile_write_tcl_vars (const std::map<std::string, std::string> &vars,
                                  const std::string &out_file);


/* Path of the template <dir>/<engine>_<profile>.<ext> */
std::string expr_profile_template (const std::string &engine,
                                   const std::string &ext);

/* Read a whole file into text; false if it cannot be read. */
bool expr_profile_read_file (const std::string &path, std::string &text);

/*
 * Single pass over text: copy it to out, replacing every placeholder
 * @NAME@ by vars[NAME]. Inserted values are not scanned again.
 * Every placeholder seen is added to *used (if used is not NULL).
 *
 * Returns false if text contains a placeholder that is not in vars;
 * that placeholder is stored in *unknown (if unknown is not NULL).
 */
bool expr_profile_fill (const std::string &text,
                        const std::map<std::string, std::string> &vars,
                        std::string &out,
                        std::set<std::string> *used,
                        std::string *unknown);

/*
 * Instantiate the template <dir>/<engine>_<profile>.<ext> into out_file:
 * fill in vars, and check that every name in required is used and that
 * no unknown placeholder appears.
 *
 * Returns false (after printing a warning) on any problem.
 */
bool expr_profile_instantiate (const std::string &engine,
                               const std::string &ext,
                               const std::map<std::string, std::string> &vars,
                               const std::vector<std::string> &required,
                               const std::string &out_file);

#endif /* __ACT_EXPR_PROFILE_H__ */
