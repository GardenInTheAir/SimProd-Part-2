#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <jansson.h>

#include <stdbool.h>
#include <argp.h>

#include "component/link.h"
#include "component/zone.h"
#include "dot.h"
#include "plan.h"
#include "scenario.h"
#include "timeline.h"
#include "unit.h"

// Usage
// -----

#define USAGE "NAME\n\
    simprod - simulate the energy production and transport through a network\n\
\n\
SYNOPSIS\n\
    simprod [target] [arguments] \n\
\n\
DESCRIPTION\n\
    Without argument, shows this help.\n\
\n\
    If the target is 'plan', the program displays information about a plan on\n\
    stdout. If no argument is provided, a plan on an empty scenario is used.\n\
    Otherwise, a valid JSON filepath can be provided, containing the plan to\n\
    be loaded.\n\
\n\
    If the target is 'scenario', the program displays information about a\n\
    scenario on stdout. If no argument is provided, an empty scenario is\n\
    used. Otherwise, a valid JSON filepath can be provided, containing the\n\
    scenario to be loaded. The option -t|--to can also be used to specify the\n\
    output format. Currently, only two formats are allowed: 'json' (the\n\
    default) and 'dot' (the Graphviz format).\n\
\n"

// Types
// -----

// The output format to use
enum OutputFormat {
  // The output format is JSON
  JSON_OUTPUT_FORMAT,
  // The output format is DOT
  DOT_OUTPUT_FORMAT,
};

// Errors
// ------

/**
 * Reports an error about an unrecognized target
 *
 * @param target  The provided target
 */
void report_error_non_recognized_target(const char* target) {
  fprintf(stderr, "Unrecognized target: %s\n", target);
  fprintf(stderr, USAGE);
}

/**
 * Reports an error about loading a JSON value from a file
 *
 * @param error  The error found by Jansson
 */
void report_error_loading_json_from_file(json_error_t error) {
  fprintf(stderr, "Problem while loading JSON file.\n\
  	\t- Error on line number : %d\n\
  	\t- Cause of the error : %s\n", 
  	error.line, error.text);
  fprintf(stderr, USAGE);
}

// Help functions
// --------------

/**
 * Builds a scenario based on the provided input filename.
 * 
 * If no filename is provided (NULL), the built scenario is empty.
 *
 * @param scenario         The scenario to build
 * @param input_filename   The input filename
 */
void build_scenario_from_inputfile(struct Scenario* scenario, const char* input_filename) {
  if (input_filename == NULL) {
    struct Timeline timeline;
    timeline_initialize(&timeline, 0, NULL);
    scenario_initialize(scenario, &timeline);
    timeline_free(&timeline);
  } else {
    json_error_t error;
    json_t* json_input = json_load_file(input_filename, 0, &error);
    if (!json_input) {
      report_error_loading_json_from_file(error);
      exit(1);
    }
    scenario_from_json(scenario, json_input);
    json_decref(json_input);
  }
}

/**
 * Builds a plan based on the provided input filename.
 * 
 * If no filename is provided (NULL), the built plan is empty.
 *
 * @param argc The number of arguments in the command-line
 * @param argv The list of arguments in the command-line
 * @param plan The plan to build
 */
void build_plan_from_inputfile(struct Plan* plan, const char* input_filename) {
  if (input_filename == NULL) {
    struct Timeline timeline;
    timeline_initialize(&timeline, 0, NULL);
    plan_initialize(plan, &timeline);
    timeline_free(&timeline);
  } else {
    json_error_t error;
    json_t* json_input = json_load_file(input_filename, 0, &error);
    if (!json_input) {
      report_error_loading_json_from_file(error);
      exit(1);
    }
    plan_from_json(plan, json_input);
    json_decref(json_input);
  }
}

/**
 * Prints the JSON output to stdout with proper formatting.
 *
 * @param json_output The JSON output to print
 */
void print_json_output(json_t* json_output) {
  json_dumpf(json_output, stdout, JSON_INDENT(2));
  printf("\n");
}

// Targets
// -------

/**
 * Indicates if the given target is supported
 *
 * @param target  The invoked target
 * @return        True if and only if the target is supported
 */
bool is_target_supported(const char* target) {
  return strcmp(target, "scenario") == 0 ||
         strcmp(target, "plan") == 0;
}

/**
 * Processes the 'plan' target
 * 
 * @param argc The number of arguments in the command-line
 * @param argv The list of arguments in the command-line
 */
void process_plan_target(const char* input_filename) {
  struct Plan plan;
  build_plan_from_inputfile(&plan, input_filename);
  
  json_t* json_output = plan_to_json(&plan);
  print_json_output(json_output);
  json_decref(json_output);
  
  plan_free(&plan);
}

/**
 * Processes the 'scenario' target
 *
 * @param argc  The number of application arguments
 * @param argv  The application arguments
 */
void process_scenario_target(const char* input_filename, enum OutputFormat of) {
  struct Scenario scenario;
  build_scenario_from_inputfile(&scenario, input_filename);
  
  if (of == JSON_OUTPUT_FORMAT) {
    json_t* json_output = scenario_to_json(&scenario);
    print_json_output(json_output);
    json_decref(json_output);
  } else {
    dot_print_scenario(&scenario);
  }
  
  scenario_free(&scenario);
}

// Arguments parsing helpers
// -------------------------

// Structure holding command-line arguments
struct arguments {
  const char *target;			// The target
  enum OutputFormat output_format;	// The output format
  const char *input_filename;		// The input filename
};

// Structure holding command-line options
static struct argp_option options[] = {
  {"to", 't', "OUTPUT FORMAT", 0, "Set the output format as json or dot", 0},
  {0}
};

/**
 * Parse command-line options using the Argp library
 *
 * @param key	The option's key
 * @param arg	The option's argument
 * @param state	The Argp state containing the current parsing state
 * @return	0 on parsing success. Otherwise, ARGP_ERR_UNKNOWn on unknown
 *		option or other error code.
 */
static error_t parse_opt(int key, char *arg, struct argp_state *state) {
  struct arguments *arguments = state->input;
  switch (key) {
    case 't':
      if (strcmp(state->argv[1], "plan") == 0) {
        fprintf(stderr, "Unsupported option for the target 'plan'\n");
        fprintf(stderr, USAGE);
        exit(1);
      } else {
        if (arg == NULL || strcmp(arg, "json") == 0 || strcmp(arg, "dot") == 0) {
          arguments->output_format = (arg != NULL && strcmp(arg, "dot") == 0) ?
          DOT_OUTPUT_FORMAT : JSON_OUTPUT_FORMAT;
        } else {
          fprintf(stderr, "Unsupported output format: %s\n", arg);
          fprintf(stderr, USAGE);
          exit(1);
        }
      }
      break;
    case ARGP_KEY_ARG:
      if (state->arg_num == 0) {
        arguments->target = arg;
      } else if (state->arg_num == 1) {
        arguments->input_filename = arg;
      } else {
        fprintf(stderr, "Too many arguments\n");
        fprintf(stderr, USAGE);
        exit(1);
      }
      break;
    case ARGP_KEY_END:
      if (state->arg_num < 1) {
        printf(USAGE);
        exit(0);
      }
      break;
    default:
      return ARGP_ERR_UNKNOWN;
  }
  return 0;
}

// Structure defining the argp parser
static struct argp argp = {options, parse_opt, "TARGET [INPUT_FILE]", 0, 0, 0, 0};

// Main
// ----

int main(int argc, char *argv[]) {
    struct arguments arguments;
    // Set defaults for input_filename and output_format
    arguments.input_filename = NULL;
    arguments.output_format = JSON_OUTPUT_FORMAT;

    // Parse command-line arguments
    argp_parse(&argp, argc, argv, 0, 0, &arguments);

    if (!is_target_supported(arguments.target)) {
        report_error_non_recognized_target(arguments.target);
        exit(1);
    }

    if (strcmp(arguments.target, "plan") == 0) {
        process_plan_target(arguments.input_filename);
    } else if (strcmp(arguments.target, "scenario") == 0) {
        process_scenario_target(arguments.input_filename, arguments.output_format);
    }

    return 0;
}
