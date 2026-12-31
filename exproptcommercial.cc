#include "exproptcommercial.h"
#include <string.h>
#include "expr_profile.h"

/**
 * Destroy the External Expr Opt:: External Expr Opt object
 * 
 * no memory allocation on global vars, nothing to be done
 */
ExprOptCommercialHelper::~ExprOptCommercialHelper()
{
}

int ExprOptCommercialHelper::run_genus(std::string verilog_file, std::string mapped_file, std::string expr_set_name, bool metadata_only, bool use_tie_cells)
{
   /* Write the variables for this block.  Everything genus-specific --
      which library sets and analysis views exist, which reports to write,
      whether to emit the lec do-file -- is decided by the profile script
      itself, which reads these variables and branches on them.  The
      script is never generated or edited here. */
   std::string vars_file = verilog_file + ".vars.tcl";
   if (!generate_genus_profile (vars_file, verilog_file, mapped_file,
                                expr_set_name, use_tie_cells)) {
     return 1;
   }

   std::string script = expr_profile_template ("genus", "script");
   std::string cmd = "EXPROPT_VARS=" + vars_file + " genus -f " + script +
     " -abort_on_error > " + verilog_file + ".genus.log 2>&1";


  if (config_get_int("synth.expropt.verbose") == 2) printf("running: %s \n",cmd.c_str());
  else if (config_get_int("synth.expropt.verbose") == 1) { printf("."); fflush(stdout); }

  int exec_failure = system(cmd.c_str());
  if (exec_failure != 0) {
    warning ("genus synthesis failed: \"%s\" failed.", cmd.c_str());
    return exec_failure;
  }

  if (config_get_int("synth.expropt.skip_verification") == 0 && !metadata_only)
  {
    // sprintf(cmd,"lec -xl -NOGui -dofile %s.lec.do > %s.lec.do.log 2>%s.lec.do.errorlog",mapped_file.data(),mapped_file.data(),mapped_file.data());
    std::string cmd = "lec -xl -NOGui -dofile " + mapped_file + ".lec.do > " + mapped_file + ".lec.do.log 2>" + mapped_file + ".lec.do.errorlog";

    if (config_get_int("synth.expropt.verbose") == 2) printf("running: %s \n",cmd.c_str());
    else if (config_get_int("synth.expropt.verbose") == 1) { printf("."); fflush(stdout); }
    
    int exec_failure = system(cmd.c_str());
    if (exec_failure != 0) fatal_error("conformal verification failed: \"%s\" failed.", cmd.c_str());
  }
  else if (metadata_only) warning("verification skipped for metadata only mode");
  else warning("expr map result verification will be skipped, dont use mapped result for tapeout");
  return exec_failure;
}



/*
 * Write the tcl variables file the genus profile script sources.  Only
 * the per-block values are set here; every configuration setting (LIB,
 * LEF, QRC_*, TEMP_*, EFFORT, ...) is added by expr_profile_write_tcl_vars
 * from cfg_vars[], which is the single place that knows about them.
 *
 * Nothing in this function is specific to genus: the same per-block names
 * would be filled in for any script-driven synthesis tool.
 */
bool ExprOptCommercialHelper::generate_genus_profile(std::string vars_file,
                                                     std::string file_name, std::string out_file_name,
                                                     std::string process_name, bool use_tie_cells)
{
  std::map<std::string, std::string> vars;

  vars["VIN"]            = file_name;
  vars["VOUT"]           = out_file_name;
  vars["TOP"]            = process_name;
  vars["SDC"]            = file_name + ".sdc";
  vars["AREA_RPT"]       = out_file_name + ".area.log";
  vars["TIMING_RPT"]     = out_file_name + ".timing_typ.log";
  vars["TIMING_MIN_RPT"] = out_file_name + ".timing_min.log";
  vars["TIMING_MAX_RPT"] = out_file_name + ".timing_max.log";
  vars["POWER_RPT"]      = out_file_name + ".power_typ.log";
  vars["POWER_MAX_RPT"]  = out_file_name + ".power_max.log";
  vars["LEC_DO"]         = out_file_name + ".lec.do";
  vars["LEC_LOG"]        = out_file_name + ".lec.log";
  vars["TIEHILO"]        = use_tie_cells ? "unique" : "none";

  return expr_profile_write_tcl_vars (vars, vars_file);
}





/*
 * work in progress have to swicht to fscanf for float probably.
 */
double ExprOptCommercialHelper::parse_genus_log(std::string base_file_name,
						expropt_metadata type) 
{
  std::string log_name = base_file_name;

  switch (type)
  {
  case metadata_area:
  {    
    std::string regex_area("%*s %*f %*f %*f %lf");
    // we assume um^2 and we convert to m^2, depends on the liberty file unit
    log_name = base_file_name;
    log_name.append(".area.log");
    double area =  parse_and_return_max(log_name, regex_area, 0);
    area = area * 1e-12;
    return area;
    }
  case metadata_delay_typ:
  {    
      // we assume ps as set for in genus tcl
    std::string regex_delay(" Data Path:- %lf");
    log_name = base_file_name;
    log_name.append(".timing_typ.log");
    double delay =  parse_and_return_max(log_name, regex_delay, 0);
    delay = delay * 1e-12;
    return delay;
    }
  case metadata_delay_min:
  {    
      // we assume ps as set for in genus tcl
    std::string regex_delay(" Data Path:- %lf");
    log_name = base_file_name;
    log_name.append(".timing_min.log");
    double delay =  parse_and_return_max(log_name, regex_delay, 0);
    delay = delay * 1e-12;
    return delay;
    }
  case metadata_delay_max:
  {    
      // we assume ps as set for in genus tcl
    std::string regex_delay(" Data Path:- %lf");
    log_name = base_file_name;
    log_name.append(".timing_max.log");
    double delay =  parse_and_return_max(log_name, regex_delay, 0);
    delay = delay * 1e-12;
    return delay;
    }
  case metadata_power_typ:
  {    
      // we assume ps as set for in genus tcl
      std::string regex_power(" Subtotal %*f %*f %*f %lf");

      // inst libdomain cells leak(nW) dyn(nW) tot(nW)
      std::string regex_power_old("%*s %*d %*d %*f %*f %lf");
      log_name = base_file_name;
      log_name.append(".power_typ.log");
      double power =  parse_and_return_max(log_name, regex_power, 0);
      if (power == 0) {
        power =  parse_and_return_max(log_name, regex_power_old, 0);
      }
      power = power * 1e-9;
      return power;
    }
  case metadata_power_max:
  {    
      // we assume ps as set for in genus tcl
      std::string regex_power(" Subtotal %*f %*f %*f %lf");
      std::string regex_power_old("%*s %*d %*d %*f %*f %lf");
      log_name = base_file_name;
      log_name.append(".power_max.log");
      double power =  parse_and_return_max(log_name, regex_power, 0);
      if (power == 0) {
        power =  parse_and_return_max(log_name, regex_power_old, 0);
      }
      power = power * 1e-9;
      return power;
    }
  case metadata_power_typ_static:
  {    
      // we assume ps as set for in genus tcl
      std::string regex_power_static(" Subtotal %lf %*f %*f %*f");
      std::string regex_power_static_old("%*s %*d %*d %lf %*f %*f");
      log_name = base_file_name;
      log_name.append(".power_typ.log");
      double power_static = parse_and_return_max(log_name, regex_power_static, 0);
      if (power_static == 0) {
        power_static = parse_and_return_max(log_name, regex_power_static_old, 0);
        power_static = power_static * 1e-9;
      }
      return power_static;
    }
  case metadata_power_max_static:
  {    
      // we assume ps as set for in genus tcl
      std::string regex_power_static(" Subtotal %lf %*f %*f %*f");
      std::string regex_power_static_old("%*s %*d %*d %lf %*f %*f");
      log_name = base_file_name;
      log_name.append(".power_max.log");
      double power_static = parse_and_return_max(log_name, regex_power_static, 0);
      if (power_static == 0) {
        power_static = parse_and_return_max(log_name, regex_power_static_old, 0);
        power_static = power_static * 1e-9;
      }
      return power_static;
    }
    case metadata_power_typ_dynamic:
  {    
      // we assume ps as set for in genus tcl
      std::string regex_power_dynamic(" Subtotal %*f %lf %lf %*f");
      std::string regex_power_dynamic_old("%*s %*d %*d %*f %lf %*f");
      log_name = base_file_name;
      log_name.append(".power_typ.log");
      double power_dynamic = parse_and_return_sum2(log_name, regex_power_dynamic, 0);
      if (power_dynamic == 0) {
        power_dynamic = parse_and_return_max(log_name, regex_power_dynamic_old, 0);
        power_dynamic = power_dynamic * 1e-9;
      }
      return power_dynamic;
    }
  case metadata_power_max_dynamic:
  {    
      // we assume ps as set for in genus tcl
      std::string regex_power_dynamic(" Subtotal %*f %lf %lf %*f");
      std::string regex_power_dynamic_old("%*s %*d %*d %*f %lf %*f");
      log_name = base_file_name;
      log_name.append(".power_max.log");
      double power_dynamic = parse_and_return_sum2(log_name, regex_power_dynamic, 0);
      if (power_dynamic == 0) {
        power_dynamic = parse_and_return_max(log_name, regex_power_dynamic_old, 0);
        power_dynamic = power_dynamic * 1e-9;
      }
      return power_dynamic;
    }
  default:
      return -1;
    break;
  }
}

double ExprOptCommercialHelper::parse_and_return_max(std::string filename, std::string parse_format, double failure_value, bool fail_if_file_does_no_exist)
{
  
  std::ifstream log_stream;
  log_stream.open(filename);
  if (!log_stream.is_open())
  {
    if (fail_if_file_does_no_exist) fatal_error("could not open file %s for reading", filename.c_str());
    return failure_value;
  } 
  std::string current_line = ""; 
  double return_value = failure_value;
  double value_buffer = 0;
  bool first = true;
  while (std::getline(log_stream, current_line))
  {
    if (sscanf(current_line.c_str(),parse_format.c_str(), &value_buffer) == 1)
    {
      if (first)
      {
        return_value = value_buffer;
        first = false;
      }
      else if (value_buffer > return_value) return_value = value_buffer;
    }
  }
  log_stream.close();
  return return_value;
}

double ExprOptCommercialHelper::parse_and_return_sum2(std::string filename, std::string parse_format, double failure_value, bool fail_if_file_does_no_exist)
{
  
  std::ifstream log_stream;
  log_stream.open(filename);
  if (!log_stream.is_open())
  {
    if (fail_if_file_does_no_exist) fatal_error("could not open file %s for reading", filename.c_str());
    return failure_value;
  } 
  std::string current_line = ""; 
  double return_value = failure_value;
  double value_buffer = 0;
  double value_buffer2 = 0;
  bool first = true;
  while (std::getline(log_stream, current_line))
  {
    if (sscanf(current_line.c_str(),parse_format.c_str(), &value_buffer, &value_buffer2) == 2)
    {
      if (first)
      {
        return_value = value_buffer + value_buffer2;
        first = false;
      }
      else if (value_buffer + value_buffer2 > return_value) return_value = value_buffer + value_buffer2;
    }
  }
  log_stream.close();
  return return_value;
}
