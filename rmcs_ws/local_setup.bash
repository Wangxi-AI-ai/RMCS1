#!/usr/bin/env bash
# generated from colcon_bash/shell/template/prefix_chain.bash.em

# This script extends the environment with the environment of other workspaces.

# function to source a script with conditional echo
_colcon_prefix_chain_bash_source_script() {
  if [ -f "$1" ]; then
    if [ -n "$COLCON_TRACE" ]; then
      echo "# . \"$1\""
    fi
    . "$1"
  else
    echo "not found: \"$1\"" 1>&2
  fi
}

# source chained prefixes
_colcon_prefix_chain_bash_source_script "/opt/ros/humble/local_setup.bash"

# source this prefix
_colcon_prefix_chain_bash_source_script "$COLCON_CURRENT_PREFIX/local_setup.bash"
