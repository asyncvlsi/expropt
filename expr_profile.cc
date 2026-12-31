/*************************************************************************
 *
 *  expr_profile.cc -- synthesis profiles for external expression
 *  optimization (see expr_profile.h)
 *
 **************************************************************************
 */
#include "expr_profile.h"
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <common/config.h>
#include <common/misc.h>
#include <cstdio>

// returns the name of the selected profile
std::string expr_profile_name ()
{
  if (!config_exists ("synth.expropt.profile")) {
    return "default";
  }
  return config_get_string ("synth.expropt.profile");
}

std::string expr_profile_dir ()
{
  if (config_exists ("synth.expropt.profile_dir")) {
    return config_get_string ("synth.expropt.profile_dir");
  }
  const char *home = getenv ("ACT_HOME");
  const char *tech = getenv ("ACT_TECH");
  return std::string (home ? home : ".") + "/conf/" +
    (tech ? tech : "generic") + "/expropt_profiles";
}

std::string expr_profile_template (const std::string &engine,
                                   const std::string &ext)
{
  return expr_profile_dir () + "/" + engine + "_" + expr_profile_name () +
    "." + ext;
}


/* This table will be global across all the tools. it contains default values for all tools.  
 */
enum cfg_type { CFG_STR, CFG_INT, CFG_REAL, CFG_EFFORT };
static const struct { const char *name; const char *key; cfg_type t; const char *dflt; } 
cfg_vars[] = {
  { "LIB",           "synth.liberty.typical",                     CFG_STR,     NULL  },
  { "LIB_MAX_DELAY", "synth.liberty.max_delay",                   CFG_STR,    "none" },
  { "LIB_MIN_DELAY", "synth.liberty.min_delay",                   CFG_STR,    "none" },
  { "LIB_MAX_POWER", "synth.liberty.max_power",                   CFG_STR,    "none" },
  { "LEF",           "synth.expropt.lef",                         CFG_STR,    "none" },
  { "CAPTABLE",      "synth.expropt.captable",                    CFG_STR,    "none" },
  { "SEARCHPATH",    "synth.expropt.genus.searchpath",            CFG_STR,    "none" },
  { "DRIVING_CELL",  "synth.expropt.driving_cell",                CFG_STR,    "none" },
  { "TIMING_SDC",    "synth.expropt.genus.timing_constraint_sdf", CFG_STR,    "none" },
  { "QRC_RCMIN",     "synth.expropt.genus.qrc_rcmin",             CFG_STR,    "none" },
  { "QRC_RCTYP",     "synth.expropt.genus.qrc_rctyp",             CFG_STR,    "none" },
  { "QRC_RCMAX",     "synth.expropt.genus.qrc_rcmax",             CFG_STR,    "none" },
  { "TEMP_LOW",      "synth.expropt.genus.lowtemp",               CFG_INT,    "0"     },
  { "TEMP_TYP",      "synth.expropt.genus.typtemp",               CFG_INT,    "27"    },
  { "TEMP_HIGH",     "synth.expropt.genus.hightemp",              CFG_INT,    "0"     },
  { "SKIP_VERIF",    "synth.expropt.skip_verification",           CFG_INT,    "0"     },
  { "EFFORT",        "synth.expropt.synthesis_effort",            CFG_EFFORT, "2"     },
  { "LOAD",          "synth.expropt.default_load",                CFG_REAL,   "1.0"   },
  { "POWER_PERIOD",  "synth.expropt.dynamic_power_period",        CFG_REAL,   "10e-9" },
};


/* read the general table cfg_vars[], loads it into the ACT config system. 
 */
void expr_profile_init_defaults ()
{
    for(const auto &v : cfg_vars) {
        if(!v.dflt) continue;
        switch (v.t) {
            case CFG_STR:    config_set_default_string(v.key,v.dflt); break;
            case CFG_INT:
            case CFG_EFFORT: config_set_default_int(v.key, atoi(v.dflt)); break;
            case CFG_REAL:   config_set_default_real(v.key, atof(v.dflt)); break;
        }
    }
}


/* current value of a variable passed as a sting. 
 * the value get converted in the proper unset value in case it is unset. 
 * "" for a string, and 0 for a number. 
 * a template can then test if {$LEF ne ""}  for example. 
 */
static std::string cfg_value (const char *key, cfg_type t)
{
    char buf[64];
    
    // convert the effor number [0,1,2] into [low,medium,high]
    if(t==CFG_EFFORT){
        static const char *lvl[] = {"low","medium","high"};
        int e = config_exists (key) ? config_get_int (key): 2;
        return lvl[(e<0 || e>2) ? 2 : e];
    }
    // convert default strings into "" and numbers into "0".
    if (!config_exists(key)){
        return (t==CFG_STR) ? "" : "0";
    }
    // reads default values from the table 
    std::string val;
    switch(t){
        case CFG_STR:  val = config_get_string (key); break;
        case CFG_INT:  val = std::to_string (config_get_int (key)); break;
        case CFG_REAL: snprintf (buf,sizeof buf, "%g", config_get_real (key)); break;
        default: break;
    }
    if(t==CFG_REAL) val=buf;
    return (val=="none") ? ((t==CFG_STR) ? "" : "0" ) : val;
}




/* add the global settings from expropt.conf (LIB, LEF, TEMP_*, EFFORT, ...)
 * to vars as template placeholders.  A setting that is unset or "none" gets
 * its neutral value ("" or 0); it is not left out. */
void expr_profile_config_vars (std::map<std::string, std::string> &vars)
{
  for (const auto &v : cfg_vars) {
    vars[v.name] = cfg_value (v.key, v.t);
  }
}


bool expr_profile_read_file (const std::string &path, std::string &text)
{
  std::ifstream in (path);
  if (!in) {
    return false;
  }
  std::stringstream ss;
  ss << in.rdbuf ();
  text = ss.str ();
  return true;
}

static bool write_file (const std::string &path, const std::string &text)
{
  std::ofstream out (path);
  if (!out) {
    return false;
  }
  out << text;
  return out.good ();
}

/* Can s be wrapped in tcl braces?  Braces are the only tcl quoting form
 * that passes a value through untouched -- no $ or [] substitution -- but
 * they cannot express an unbalanced brace or a trailing backslash.  Real
 * paths never contain either, so refuse rather than emit a script that
 * fails deep inside the synthesis tool with an unhelpful message.
 */
static bool tcl_brace_ok (const std::string &s)
{
  int depth = 0;
  for (size_t i = 0; i < s.size (); i++) {
    if (s[i] == '\\') {
      if (i + 1 == s.size ()) return false;	/* trailing backslash */
      i++;					/* skip the escaped char */
      continue;
    }
    if (s[i] == '{') depth++;
    else if (s[i] == '}' && --depth < 0) return false;
  }
  return depth == 0;
}

/*
 * Write every variable to out_file as tcl `set NAME {value}'.  One line
 * for EVERY name in cfg_vars[], not just the ones that are set: an unset
 * string becomes "" and an unset number becomes 0, so a tool script can
 * branch on   if {$LEF ne ""}   and pick up only what it needs.
 *
 * Names in vars are added on top of the table, and override it; that is
 * where the per-block values (VIN, VOUT, TOP, report paths) go.
 */
bool expr_profile_write_tcl_vars (const std::map<std::string, std::string> &vars,
                                  const std::string &out_file)
{
  std::map<std::string, std::string> all;

  for (const auto &v : cfg_vars) {
    all[v.name] = cfg_value (v.key, v.t);
  }
  /* so a profile script can source a body shared by its sibling profiles */
  all["PROFILE_DIR"] = expr_profile_dir ();
  all["PROFILE"] = expr_profile_name ();

  for (const auto &kv : vars) {
    all[kv.first] = kv.second;
  }

  /* the one setting with no sensible default */
  if (all["LIB"].empty ()) {
    warning ("please define \"synth.liberty.typical\" in expropt.conf");
    return false;
  }

  /* std::map iterates sorted, so the file is deterministic */
  std::string out = "# generated by expropt -- do not edit\n";
  for (const auto &kv : all) {
    if (!tcl_brace_ok (kv.second)) {
      warning ("value of %s cannot be tcl brace-quoted: `%s'",
               kv.first.c_str(), kv.second.c_str());
      return false;
    }
    out += "set " + kv.first + " {" + kv.second + "}\n";
  }
  return write_file (out_file, out);
}

static bool is_name_char (char c)
{
  return isupper ((unsigned char) c) || isdigit ((unsigned char) c) || c == '_';
}

bool expr_profile_fill (const std::string &text,
                        const std::map<std::string, std::string> &vars,
                        std::string &out,
                        std::set<std::string> *used,
                        std::string *unknown)
{
  out.clear ();
  out.reserve (text.size ());

  size_t pos = 0;
  while (pos < text.size ()) {
    size_t at = text.find ('@', pos);
    if (at == std::string::npos) {
      out.append (text, pos, std::string::npos);
      break;
    }
    /* copy everything up to the '@' */
    out.append (text, pos, at - pos);

    /* is this the start of a placeholder @NAME@ ? */
    size_t end = at + 1;
    while (end < text.size () && is_name_char (text[end])) {
      end++;
    }
    if (end > at + 1 && end < text.size () && text[end] == '@') {
      std::string name = text.substr (at + 1, end - at - 1);
      std::map<std::string, std::string>::const_iterator it = vars.find (name);
      if (it == vars.end ()) {
        if (unknown) {
          *unknown = "@" + name + "@";
        }
        return false;
      }
      out += it->second;
      if (used) {
        used->insert (name);
      }
      pos = end + 1;
    }
    else {
      /* a lone '@': copy it and continue right after it */
      out += '@';
      pos = at + 1;
    }
  }
  return true;
}



bool expr_profile_instantiate (const std::string &engine,
                               const std::string &ext,
                               const std::map<std::string, std::string> &vars,
                               const std::vector<std::string> &required,
                               const std::string &out_file)
{
  std::string path = expr_profile_template (engine, ext);
  std::string text;

  if (!expr_profile_read_file (path, text)) {
    warning ("synthesis profile `%s': cannot read template `%s'",
             expr_profile_name ().c_str(), path.c_str());
    return false;
  }

  std::string filled, unknown;
  std::set<std::string> used;
  // error out if not all the settings for this profile have been defined 
  if (!expr_profile_fill (text, vars, filled, &used, &unknown)) {
    warning ("template `%s' uses %s, which has no value; if it is a setting, "
            "define it in expropt.conf", path.c_str(),unknown.c_str());
    return false;
  }

  for (size_t i = 0; i < required.size (); i++) {
    if (used.find (required[i]) == used.end ()) {
      warning ("template `%s' does not use required placeholder @%s@",
               path.c_str(), required[i].c_str());
      return false;
    }
  }

  if (!write_file (out_file, filled)) {
    warning ("cannot write `%s'", out_file.c_str());
    return false;
  }
  return true;
}
