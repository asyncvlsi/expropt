#ifndef __EXPR_COM_OPT_H__
#define __EXPR_COM_OPT_H__

#include <act/act.h>
#include <string>
#include <regex>
#include <fstream>
#include "expropt.h"

/*
 * ExternalExprOpt is an interface that wrapps the synthesis, optimisation and mapping to cells of a set of act expr.
 * it will also give you metadata back if the software supports it. 
 */
class ExprOptCommercialHelper
{
public:
    
    /**
     * Construct a new External Exp Opt generator, supply it with all the settings needed.
     * most of the technology settings are loaded via the configuration file expropt.conf
     * 
     * @param datapath_syntesis_tool which tool to use, see expr_mapping_software
     * @param mapping_target are we mapping for bundled data or qdi
     * @param expr_file_path the output file path, this is the file all the optimised expression blocks will be saved to. if empty only metadata will be extracted.
     * @param exprid_prefix optional - the prefix for all in and outputs  - if integer id mode is used
     * @param block_prefix the prefix for the expression block - if integer id mode is used
     */
    /* Nothing to do: every setting this engine uses is registered by
       expr_profile_init_defaults(), and expropt.conf is read, by
       ExternalExprOpt::_init_defaults() -- which is the function that
       dlopens this plugin, so it has always run by the time we get here. */
    ExprOptCommercialHelper( ) { }
    ~ExprOptCommercialHelper();

    /**
     * work in progress value extraction from genus logs, area is also possible in abc, @todo abc timing is not known if printable.
     * 
     * @param log_file_name the log file, acutally the base name the individual reports are speperate for each case
     * @return ExprBlockInfo* the datastructure with the result data
     */
     double parse_genus_log(std::string base_file_name, expropt_metadata type);

    int run_genus(std::string verilog_file, std::string mapped_file,
                  std::string expr_set_name, bool metadata_only = false,
                  bool use_tie_cells = false);

private:
    /* Write the tcl variables file that the genus profile script sources;
       false (with a warning) if it cannot be written. */
    bool generate_genus_profile(std::string vars_file,
                                std::string file_name, std::string out_file_name,
                                std::string process_name, bool use_tie_cells = false);

    double parse_and_return_max(std::string filename, std::string parse_format, double failure_value = 0, 
                                bool fail_if_file_does_no_exist = false);
    double parse_and_return_sum2(std::string filename, std::string parse_format, double failure_value = 0, 
                                 bool fail_if_file_does_no_exist = false);

};
#endif


