#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define MAX_LINE 1024
#define MAX_CONSTS 512
#define MAX_TOKEN 64

static char constants[MAX_CONSTS][MAX_TOKEN];
static int const_count = 0;
static int emit_const_index = 0;

static int is_number(const char *token)
{
   char *end;

   errno = 0;
   strtod(token, &end);

   return errno == 0 && end != token && *end == '\0';
}

static int is_binary_op(const char *token)
{
   return strcmp(token, "+") == 0 || strcmp(token, "-") == 0 ||
          strcmp(token, "*") == 0 || strcmp(token, "/") == 0;
}

static int is_unary_op(const char *token)
{
   return strcmp(token, "sin") == 0 || strcmp(token, "cos") == 0 ||
          strcmp(token, "tan") == 0 || strcmp(token, "ctg") == 0;
}

static void add_const(const char *value)
{
   if (const_count >= MAX_CONSTS)
   {
      fprintf(stderr, "Too many constants.\n");
      exit(1);
   }

   snprintf(constants[const_count], MAX_TOKEN, "%s", value);
   const_count++;
}

static int is_const_token(const char *token)
{
   return strcmp(token, "e") == 0 || strcmp(token, "pi") == 0 ||
          is_number(token);
}

static void collect_constants(char *line)
{
   char *token = strtok(line, " \t\r\n");

   while (token != NULL)
   {
      if (strcmp(token, "e") == 0)
      {
         add_const("2.71828182845904509e+00");
      }
      else if (strcmp(token, "pi") == 0)
      {
         add_const("3.14159265358979312e+00");
      }
      else if (is_number(token))
      {
         char value[MAX_TOKEN];
         double number = strtod(token, NULL);

         snprintf(value, sizeof(value), "%.17e", number);
         add_const(value);
      }
      token = strtok(NULL, " \t\r\n");
   }
}

static void emit_binary(FILE *out, const char *token)
{
   if (strcmp(token, "+") == 0)
   {
      fprintf(out, "    faddp\n");
   }
   else if (strcmp(token, "-") == 0)
   {
      fprintf(out, "    fstp qword [tmp]\n");
      fprintf(out, "    fsub qword [tmp]\n");
   }
   else if (strcmp(token, "*") == 0)
   {
      fprintf(out, "    fmulp\n");
   }
   else
   {
      fprintf(out, "    fstp qword [tmp]\n");
      fprintf(out, "    fdiv qword [tmp]\n");
   }
}

static void emit_unary(FILE *out, const char *token)
{
   if (strcmp(token, "sin") == 0)
   {
      fprintf(out, "    fsin\n");
   }
   else if (strcmp(token, "cos") == 0)
   {
      fprintf(out, "    fcos\n");
   }
   else if (strcmp(token, "tan") == 0)
   {
      fprintf(out, "    fptan\n");
      fprintf(out, "    fstp st0\n");
   }
   else
   {
      fprintf(out, "    fptan\n");
      fprintf(out, "    fstp st0\n");
      fprintf(out, "    fstp qword [tmp]\n");
      fprintf(out, "    fld1\n");
      fprintf(out, "    fdiv qword [tmp]\n");
   }
}

static void emit_function(FILE *out, int number, char *line)
{
   int depth = 0;
   char *token;

   fprintf(out, "\nfunc%d:\n", number);
   fprintf(out, "    push ebp\n");
   fprintf(out, "    mov ebp, esp\n");

   token = strtok(line, " \t\r\n");
   while (token != NULL)
   {
      if (strcmp(token, "x") == 0)
      {
         fprintf(out, "    fld qword [ebp + 8]\n");
         depth++;
      }
      else if (is_const_token(token))
      {
         fprintf(out, "    fld qword [const%d]\n", emit_const_index);
         emit_const_index++;
         depth++;
      }
      else if (is_binary_op(token))
      {
         if (depth < 2)
         {
            fprintf(stderr, "Not enough operands for '%s'.\n", token);
            exit(1);
         }
         emit_binary(out, token);
         depth--;
      }
      else if (is_unary_op(token))
      {
         if (depth < 1)
         {
            fprintf(stderr, "Not enough operands for '%s'.\n", token);
            exit(1);
         }
         emit_unary(out, token);
      }
      else
      {
         fprintf(stderr, "Unknown token: %s\n", token);
         exit(1);
      }

      token = strtok(NULL, " \t\r\n");
   }

   if (depth != 1)
   {
      fprintf(stderr, "Expression %d has invalid stack depth.\n", number);
      exit(1);
   }

   fprintf(out, "    mov esp, ebp\n");
   fprintf(out, "    pop ebp\n");
   fprintf(out, "    ret\n");
}

int main(int argc, char *argv[])
{
   FILE *in;
   FILE *out;
   double left;
   double right;
   char line[MAX_LINE];
   char funcs[3][MAX_LINE];
   int i;

   if (argc != 3)
   {
      fprintf(stderr, "Usage: %s SPEC_FILE OUTPUT_ASM\n", argv[0]);
      return 1;
   }

   in = fopen(argv[1], "r");
   if (in == NULL)
   {
      perror(argv[1]);
      return 1;
   }

   if (fgets(line, sizeof(line), in) == NULL ||
       sscanf(line, "%lf %lf", &left, &right) != 2)
   {
      fprintf(stderr, "Invalid interval line.\n");
      fclose(in);
      return 1;
   }

   for (i = 0; i < 3; i++)
   {
      if (fgets(funcs[i], sizeof(funcs[i]), in) == NULL)
      {
         fprintf(stderr, "Missing function %d.\n", i + 1);
         fclose(in);
         return 1;
      }
   }

   fclose(in);

   for (i = 0; i < 3; i++)
   {
      char copy[MAX_LINE];

      strncpy(copy, funcs[i], sizeof(copy));
      copy[sizeof(copy) - 1] = '\0';
      collect_constants(copy);
   }

   out = fopen(argv[2], "w");
   if (out == NULL)
   {
      perror(argv[2]);
      return 1;
   }

   fprintf(out, "section .data\n");
   fprintf(out, "    global spec_left, spec_right\n");
   fprintf(out, "    spec_left dq %.17e\n", left);
   fprintf(out, "    spec_right dq %.17e\n", right);
   fprintf(out, "    tmp dq 0.0\n");

   for (i = 0; i < const_count; i++)
   {
      fprintf(out, "    const%d dq %s\n", i, constants[i]);
   }

   fprintf(out, "\nsection .text\n");
   fprintf(out, "global func1, func2, func3\n");

   emit_const_index = 0;
   for (i = 0; i < 3; i++)
   {
      emit_function(out, i + 1, funcs[i]);
   }

   fclose(out);
   return 0;
}
