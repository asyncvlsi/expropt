/*************************************************************************
 *
 *  Copyright (c) 2024 Rajit Manohar
 *
 *  This program is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU General Public License
 *  as published by the Free Software Foundation; either version 2
 *  of the License, or (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 51 Franklin Street, Fifth Floor,
 *  Boston, MA  02110-1301, USA.
 *
 **************************************************************************
 */
#include "expropt.h"
#include "exproptcommercial.h"
#include <string.h>
#include <stdio.h>

extern "C"
bool genus_run (act_syn_info *s)
{
  ExprOptCommercialHelper *helper = new ExprOptCommercialHelper();
  
  s->space = helper;

  int exec_failure = helper->run_genus(s->v_in, s->v_out, s->toplevel,
				       false, s->use_tie_cells);
  
  if (exec_failure != 0) {
    return false;
  }
  
  return true;
}


extern "C"
double genus_get_metric (act_syn_info *s, expropt_metadata type)
{
  ExprOptCommercialHelper *helper = (ExprOptCommercialHelper *) s->space;
  std::string genus_log = s->v_out;
  return helper->parse_genus_log (genus_log, type);
}

extern "C"
void genus_cleanup (act_syn_info *s)
{
  char cmd[4096];

  std::string lec_out = ".";
  lec_out.append ("/noneq.*.");

  char *tmp;
  if (strlen (s->toplevel.c_str()) > 128) {
    tmp = Strdup (s->toplevel.c_str());
    tmp[128] = '\0';
    lec_out.append (tmp);
    lec_out.append ("*");
    FREE (tmp);
  }
  else {
    lec_out.append (s->toplevel);
  }
  lec_out.append (".*");
  
  snprintf(cmd, 4096, "rm %s && rm %s && rm %s.* && rm %s.* && rm -r fv* && rm -r rtl_fv* && rm %s && rm genus.*",
	   s->v_out.c_str(), s->v_in.c_str(),
	   s->v_out.c_str(), s->v_in.c_str(),
	   lec_out.data());

  system (cmd);
}
