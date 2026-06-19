#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define MAX_LINE 1024
#define MAX_CONSTS 2048
#define MAX_TOKEN 64
#define MAX_STACK 1024

enum node_type
{
   NODE_CONST,
   NODE_X,
   NODE_BINARY,
   NODE_UNARY
};

struct node
{
   enum node_type type;
   char op[MAX_TOKEN];
   char value[MAX_TOKEN];
   int const_index;
   struct node *left;
   struct node *right;
};

static char constants[MAX_CONSTS][MAX_TOKEN];
static int const_count = 0;

static void copy_string(char *dest, const char *src, int size)
{
   snprintf(dest, size, "%s", src);
}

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

static struct node *new_node(enum node_type type)
{
   struct node *node = calloc(1, sizeof(*node));

   if (node == NULL)
   {
      fprintf(stderr, "Out of memory.\n");
      exit(1);
   }

   node->type = type;
   node->const_index = -1;
   return node;
}

static struct node *new_const_value(const char *value)
{
   struct node *node = new_node(NODE_CONST);

   copy_string(node->value, value, MAX_TOKEN);
   return node;
}

static struct node *new_const_token(const char *token)
{
   char value[MAX_TOKEN];
   double number;

   if (strcmp(token, "e") == 0)
   {
      return new_const_value("2.71828182845904509e+00");
   }
   if (strcmp(token, "pi") == 0)
   {
      return new_const_value("3.14159265358979312e+00");
   }

   number = strtod(token, NULL);
   snprintf(value, sizeof(value), "%.17e", number);
   return new_const_value(value);
}

static struct node *new_x(void)
{
   return new_node(NODE_X);
}

static struct node *new_binary(const char *op, struct node *left,
                               struct node *right)
{
   struct node *node = new_node(NODE_BINARY);

   copy_string(node->op, op, MAX_TOKEN);
   node->left = left;
   node->right = right;
   return node;
}

static struct node *new_unary(const char *op, struct node *arg)
{
   struct node *node = new_node(NODE_UNARY);

   copy_string(node->op, op, MAX_TOKEN);
   node->left = arg;
   return node;
}

static struct node *copy_tree(struct node *tree)
{
   struct node *copy = new_node(tree->type);

   copy_string(copy->op, tree->op, MAX_TOKEN);
   copy_string(copy->value, tree->value, MAX_TOKEN);
   copy->const_index = tree->const_index;

   if (tree->left != NULL)
   {
      copy->left = copy_tree(tree->left);
   }
   if (tree->right != NULL)
   {
      copy->right = copy_tree(tree->right);
   }

   return copy;
}

static struct node *parse_function(char *line)
{
   struct node *stack[MAX_STACK];
   int size = 0;
   char *token = strtok(line, " \t\r\n");

   while (token != NULL)
   {
      if (strcmp(token, "x") == 0)
      {
         stack[size++] = new_x();
      }
      else if (strcmp(token, "e") == 0 || strcmp(token, "pi") == 0 ||
               is_number(token))
      {
         stack[size++] = new_const_token(token);
      }
      else if (is_binary_op(token))
      {
         struct node *right;
         struct node *left;

         if (size < 2)
         {
            fprintf(stderr, "Not enough operands for '%s'.\n", token);
            exit(1);
         }

         right = stack[--size];
         left = stack[--size];
         stack[size++] = new_binary(token, left, right);
      }
      else if (is_unary_op(token))
      {
         struct node *arg;

         if (size < 1)
         {
            fprintf(stderr, "Not enough operands for '%s'.\n", token);
            exit(1);
         }

         arg = stack[--size];
         stack[size++] = new_unary(token, arg);
      }
      else
      {
         fprintf(stderr, "Unknown token: %s\n", token);
         exit(1);
      }

      if (size >= MAX_STACK)
      {
         fprintf(stderr, "Expression stack is too large.\n");
         exit(1);
      }

      token = strtok(NULL, " \t\r\n");
   }

   if (size != 1)
   {
      fprintf(stderr, "Invalid expression.\n");
      exit(1);
   }

   return stack[0];
}

static struct node *derivative(struct node *tree)
{
   if (tree->type == NODE_CONST)
   {
      return new_const_value("0.00000000000000000e+00");
   }
   if (tree->type == NODE_X)
   {
      return new_const_value("1.00000000000000000e+00");
   }
   if (tree->type == NODE_BINARY)
   {
      struct node *u = tree->left;
      struct node *v = tree->right;

      if (strcmp(tree->op, "+") == 0)
      {
         return new_binary("+", derivative(u), derivative(v));
      }
      if (strcmp(tree->op, "-") == 0)
      {
         return new_binary("-", derivative(u), derivative(v));
      }
      if (strcmp(tree->op, "*") == 0)
      {
         return new_binary("+",
                           new_binary("*", derivative(u), copy_tree(v)),
                           new_binary("*", copy_tree(u), derivative(v)));
      }

      return new_binary("/",
                        new_binary("-",
                                   new_binary("*", derivative(u), copy_tree(v)),
                                   new_binary("*", copy_tree(u), derivative(v))),
                        new_binary("*", copy_tree(v), copy_tree(v)));
   }

   if (strcmp(tree->op, "sin") == 0)
   {
      return new_binary("*", new_unary("cos", copy_tree(tree->left)),
                        derivative(tree->left));
   }
   if (strcmp(tree->op, "cos") == 0)
   {
      return new_binary("*",
                        new_const_value("-1.00000000000000000e+00"),
                        new_binary("*",
                                   new_unary("sin", copy_tree(tree->left)),
                                   derivative(tree->left)));
   }
   if (strcmp(tree->op, "tan") == 0)
   {
      struct node *cos_x = new_unary("cos", copy_tree(tree->left));

      return new_binary("/", derivative(tree->left),
                        new_binary("*", cos_x, copy_tree(cos_x)));
   }

   return new_binary("*",
                     new_const_value("-1.00000000000000000e+00"),
                     new_binary("/",
                                derivative(tree->left),
                                new_binary("*",
                                           new_unary("sin", copy_tree(tree->left)),
                                           new_unary("sin", copy_tree(tree->left)))));
}

static void collect_constants(struct node *tree)
{
   if (tree == NULL)
   {
      return;
   }

   if (tree->type == NODE_CONST)
   {
      if (const_count >= MAX_CONSTS)
      {
         fprintf(stderr, "Too many constants.\n");
         exit(1);
      }

      tree->const_index = const_count;
      copy_string(constants[const_count], tree->value, MAX_TOKEN);
      const_count++;
   }

   collect_constants(tree->left);
   collect_constants(tree->right);
}

static void emit_binary(FILE *out, const char *op)
{
   if (strcmp(op, "+") == 0)
   {
      fprintf(out, "    faddp\n");
   }
   else if (strcmp(op, "-") == 0)
   {
      fprintf(out, "    fstp qword [tmp]\n");
      fprintf(out, "    fsub qword [tmp]\n");
   }
   else if (strcmp(op, "*") == 0)
   {
      fprintf(out, "    fmulp\n");
   }
   else
   {
      fprintf(out, "    fstp qword [tmp]\n");
      fprintf(out, "    fdiv qword [tmp]\n");
   }
}

static void emit_unary(FILE *out, const char *op)
{
   if (strcmp(op, "sin") == 0)
   {
      fprintf(out, "    fsin\n");
   }
   else if (strcmp(op, "cos") == 0)
   {
      fprintf(out, "    fcos\n");
   }
   else if (strcmp(op, "tan") == 0)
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

static void emit_expression(FILE *out, struct node *tree)
{
   if (tree->type == NODE_CONST)
   {
      fprintf(out, "    fld qword [const%d]\n", tree->const_index);
   }
   else if (tree->type == NODE_X)
   {
      fprintf(out, "    fld qword [ebp + 8]\n");
   }
   else if (tree->type == NODE_BINARY)
   {
      emit_expression(out, tree->left);
      emit_expression(out, tree->right);
      emit_binary(out, tree->op);
   }
   else
   {
      emit_expression(out, tree->left);
      emit_unary(out, tree->op);
   }
}

static void emit_function(FILE *out, const char *name, struct node *tree)
{
   fprintf(out, "\n%s:\n", name);
   fprintf(out, "    push ebp\n");
   fprintf(out, "    mov ebp, esp\n");
   emit_expression(out, tree);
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
   struct node *trees[3];
   struct node *derivatives[3];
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
      trees[i] = parse_function(funcs[i]);
      derivatives[i] = derivative(trees[i]);
      collect_constants(trees[i]);
      collect_constants(derivatives[i]);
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
   fprintf(out, "global dfunc1, dfunc2, dfunc3\n");

   emit_function(out, "func1", trees[0]);
   emit_function(out, "func2", trees[1]);
   emit_function(out, "func3", trees[2]);
   emit_function(out, "dfunc1", derivatives[0]);
   emit_function(out, "dfunc2", derivatives[1]);
   emit_function(out, "dfunc3", derivatives[2]);

   fclose(out);
   return 0;
}
