#include <stdio.h>
#include <getopt.h>
#include <stdlib.h>
#include <math.h>

extern double func1(double x);
extern double func2(double x);
extern double func3(double x);

#ifdef GENERATED_FUNCTIONS
extern double spec_left;
extern double spec_right;
extern double dfunc1(double x);
extern double dfunc2(double x);
extern double dfunc3(double x);
#endif

// Precision for finding roots
double eps1 = 0.000001;
// Precision for calculating integrals
double eps2 = 0.000001;

// Number of iterations in the last root call
unsigned root_iterations = 0; 

typedef double afunc(double);

double root(afunc *f, afunc *g, double a, double b, double eps); 
#if !defined(ROOT_BISECTION) && !defined(ROOT_CHORD)
#define ROOT_BISECTION
#endif

#if defined(ROOT_BISECTION) && defined(ROOT_CHORD)
#error "Choose only one root method"
#endif

// Finding the intersection of functions using the bisection method
#ifdef ROOT_BISECTION
double root(afunc *f, afunc *g, double a, double b, double eps) 
{
   root_iterations = 0;
   double l_val = f(a) - g(a);
   double r_val = f(b) - g(b);
   if (l_val * r_val > 0)
   {
      printf("Sign of functions is same!\n");
      return 0;
   }
   while (b - a > eps)
   {
      root_iterations++;
      double mid = (a + b) / 2;
      double mid_val = f(mid) - g(mid);
      if (l_val > 0)
      {
         if (mid_val < 0)
         {
            r_val = mid_val;
            b = mid;
         }
         else 
         {
            l_val = mid_val;
            a = mid;
         }
      }
      else 
      {
         if (mid_val > 0)
         {
            r_val = mid_val;
            b = mid;
         }
         else 
         {
            l_val = mid_val;
            a = mid;
         }
      }
   }
   return a;
}
#endif

// Finding the intersection of functions using the chord method
#ifdef ROOT_CHORD
double root(afunc *f, afunc *g, double a, double b, double eps)
{
   double l_val;
   double r_val;
   double prev;
   double cur;

   root_iterations = 0;
   l_val = f(a) - g(a);
   r_val = f(b) - g(b);

   if (l_val * r_val > 0)
   {
      printf("Sign of functions is same!\n");
      return 0;
   }

   cur = a;
   prev = cur + 2.0 * eps;
   while (fabs(cur - prev) > eps)
   {
      double cur_val;

      prev = cur;
      cur = (a * r_val - b * l_val) / (r_val - l_val);
      cur_val = f(cur) - g(cur);
      root_iterations++;

      if (fabs(cur_val) < eps)
      {
         return cur;
      }

      if (l_val * cur_val < 0)
      {
         b = cur;
         r_val = cur_val;
      }
      else
      {
         a = cur;
         l_val = cur_val;
      }
   }

   return cur;
}
#endif

double integral(afunc *f, double a, double b, double eps);
// Calculation of the integral
double integral(afunc *f, double a, double b, double eps)
{
   int n = 2;
   double fa, fb, h, sum_old, sum_new, I_n, I_2n;

   if (a > b)
   {
      return -integral(f, b, a, eps);
   }

   fa = f(a);
   fb = f(b);
   h = (b - a) / 2;
   sum_old = f(a + h);
   I_n = h / 3 * (fa + 4.0 * sum_old + fb);
   
   while (1)
   {
      n *= 2;
      h = (b - a) / n;

      sum_new = 0;
      for (int i = 1; i < n; i += 2)
      {
         sum_new += f(a + i * h);
      }

      I_2n = h / 3 * (fa + sum_new * 4.0 + sum_old * 2.0 + fb);
      if ((1.0 / 15) * fabs(I_2n - I_n) < eps)
      {
         return I_2n;
      }
      sum_old += sum_new;
      I_n = I_2n;
   }
}

double sub_func13(double x);

double sub_func13(double x)
{
   return func1(x) - func3(x);
}

double sub_func12(double x);

double sub_func12(double x)
{
   return func1(x) - func2(x);
}

#ifdef GENERATED_FUNCTIONS
static afunc *diff_func1;
static afunc *diff_func2;

static double abs_pair_diff(double x)
{
   return fabs(diff_func1(x) - diff_func2(x));
}

// Finding the intersection using Newton method and generated derivatives
static double root_newton(afunc *f, afunc *g, afunc *df, afunc *dg,
                          double a, double b, double eps)
{
   double prev;
   double cur = (a + b) / 2.0;

   root_iterations = 0;
   prev = cur + 2.0 * eps;

   while (fabs(cur - prev) > eps)
   {
      double value = f(cur) - g(cur);
      double deriv = df(cur) - dg(cur);

      if (fabs(deriv) < 1e-12)
      {
         return root(f, g, a, b, eps);
      }

      prev = cur;
      cur = cur - value / deriv;
      root_iterations++;

      if (cur < a || cur > b)
      {
         return root(f, g, a, b, eps);
      }
   }

   return cur;
}

static int find_pair_root(afunc *f, afunc *g, afunc *df, afunc *dg,
                          double left, double right, double *result,
                          unsigned *iterations)
{
   int i;
   int parts = 10000;
   double step = (right - left) / parts;
   double prev_x = left;
   double prev_val = f(prev_x) - g(prev_x);

   for (i = 1; i <= parts; i++)
   {
      double cur_x = left + i * step;
      double cur_val = f(cur_x) - g(cur_x);

      if (fabs(prev_val) < eps1)
      {
         *result = prev_x;
         *iterations = 0;
         return 1;
      }

      if (prev_val * cur_val <= 0)
      {
         *result = root_newton(f, g, df, dg, prev_x, cur_x, eps1);
         *iterations = root_iterations;
         return 1;
      }

      prev_x = cur_x;
      prev_val = cur_val;
   }

   return 0;
}

static void sort_generated_roots(double *roots, afunc **left_funcs,
                                 afunc **right_funcs)
{
   int i;
   int j;
   double tmp;

   for (i = 0; i < 2; i++)
   {
      for (j = i + 1; j < 3; j++)
      {
         if (roots[i] > roots[j])
         {
            afunc *tmp_func;

            tmp = roots[i];
            roots[i] = roots[j];
            roots[j] = tmp;

            tmp_func = left_funcs[i];
            left_funcs[i] = left_funcs[j];
            left_funcs[j] = tmp_func;

            tmp_func = right_funcs[i];
            right_funcs[i] = right_funcs[j];
            right_funcs[j] = tmp_func;
         }
      }
   }
}

static int calculate_generated(double *x12, double *x13, double *x23,
                               unsigned *it12, unsigned *it13,
                               unsigned *it23, double *area)
{
   double left = spec_left;
   double right = spec_right;
   double roots[3];
   afunc *left_funcs[3];
   afunc *right_funcs[3];

   if (!find_pair_root(func1, func2, dfunc1, dfunc2, left, right, x12, it12))
   {
      fprintf(stderr, "Cannot find intersection of functions 1 and 2.\n");
      return 0;
   }
   if (!find_pair_root(func1, func3, dfunc1, dfunc3, left, right, x13, it13))
   {
      fprintf(stderr, "Cannot find intersection of functions 1 and 3.\n");
      return 0;
   }
   if (!find_pair_root(func2, func3, dfunc2, dfunc3, left, right, x23, it23))
   {
      fprintf(stderr, "Cannot find intersection of functions 2 and 3.\n");
      return 0;
   }

   roots[0] = *x12;
   left_funcs[0] = func1;
   right_funcs[0] = func2;

   roots[1] = *x13;
   left_funcs[1] = func1;
   right_funcs[1] = func3;

   roots[2] = *x23;
   left_funcs[2] = func2;
   right_funcs[2] = func3;

   sort_generated_roots(roots, left_funcs, right_funcs);

   diff_func1 = left_funcs[0];
   diff_func2 = right_funcs[0];
   *area = integral(abs_pair_diff, roots[0], roots[1], eps2);

   diff_func1 = left_funcs[2];
   diff_func2 = right_funcs[2];
   *area += integral(abs_pair_diff, roots[1], roots[2], eps2);

   return 1;
}
#endif

static double test_func_x(double x)
{
   return x;
}

// Test functions for root and integral checks
static double test_func_two(double x)
{
   (void)x;
   return 2.0;
}

static double test_func_square(double x)
{
   return x * x;
}

static double test_func_neg_x(double x)
{
   return -x;
}

// Getting a function pointer by number
static afunc *get_function_by_number(int number)
{
   switch (number)
   {
      case 1:
         return func1;
      case 2:
         return func2;
      case 3:
         return func3;
      case 4:
         return test_func_x;
      case 5:
         return test_func_two;
      case 6:
         return test_func_square;
      case 7:
         return test_func_neg_x;
      default:
         return NULL;
   }
}

static void print_help(void)
{
   printf("Usage: ./integral [OPTIONS]\n");
   printf("\n");
   printf("Options:\n");
   printf("  -h, --help                         Show help\n");
   printf("  -r, --root                         Print intersection roots\n");
   printf("  -i, --iterations                   Print root iteration counts\n");
   printf("  -R, --test-root F1:F2:A:B:E:R      Test root function\n");
   printf("  -I, --test-integral F:A:B:E:R      Test integral function\n");
}

static double relative_error(double result, double expected)
{
   double abs_error = fabs(result - expected), denom = fabs(expected);

   if (denom < 1e-12)
   {
      return abs_error;
   }

   return abs_error / denom;
}

// Testing root with arguments F1:F2:A:B:E:R
static void run_test_root(const char *arg)
{
   int f_num, g_num, count;
   double a, b, eps, expected;
   afunc *f, *g;
   double result, abs_error, rel_error;

   count = sscanf(arg, "%d:%d:%lf:%lf:%lf:%lf",
                  &f_num, &g_num, &a, &b, &eps, &expected);

   if (count != 6)
   {
      fprintf(stderr, "Invalid --test-root format. Expected F1:F2:A:B:E:R\n");
      exit(1);
   }

   f = get_function_by_number(f_num);
   g = get_function_by_number(g_num);

   if (f == NULL || g == NULL)
   {
      fprintf(stderr, "Invalid function number. Use 1, 2, 3, 4, 5, 6 or 7.\n");
      exit(1);
   }

   result = root(f, g, a, b, eps);
   abs_error = fabs(result - expected);
   rel_error = relative_error(result, expected);

   printf("%.10f %.10f %.10f\n", result, abs_error, rel_error);
}

// Testing integral with arguments F:A:B:E:R
static void run_test_integral(const char *arg)
{
   int f_num, count;
   double a, b, eps, expected;
   afunc *f;
   double result, abs_error, rel_error;

   count = sscanf(arg, "%d:%lf:%lf:%lf:%lf",
                  &f_num, &a, &b, &eps, &expected);

   if (count != 5)
   {
      fprintf(stderr, "Invalid --test-integral format. Expected F:A:B:E:R\n");
      exit(1);
   }

   f = get_function_by_number(f_num);

   if (f == NULL)
   {
      fprintf(stderr, "Invalid function number. Use 1, 2, 3, 4, 5, 6 or 7.\n");
      exit(1);
   }

   result = integral(f, a, b, eps);
   abs_error = fabs(result - expected);
   rel_error = relative_error(result, expected);

   printf("%.10f %.10f %.10f\n", result, abs_error, rel_error);
}

int main(int argc, char* argv[]) {
   int show_roots = 0;
   int show_iterations = 0;
   int opt;

   double x12;
   double x13;
   double x23;

   unsigned it12;
   unsigned it13;
   unsigned it23;
   double area;

   struct option long_options[] = {
      {"help",          no_argument,       NULL, 'h'},
      {"root",          no_argument,       NULL, 'r'},
      {"iterations",    no_argument,       NULL, 'i'},
      {"test-root",     required_argument, NULL, 'R'},
      {"test-integral", required_argument, NULL, 'I'},
      {NULL,            0,                 NULL,  0 }
   };

   while ((opt = getopt_long(argc, argv, "hriR:I:", long_options, NULL)) != -1)
   {
      switch (opt)
      {
         case 'h':
            print_help();
            return 0;

         case 'r':
            show_roots = 1;
            break;

         case 'i':
            show_iterations = 1;
            break;

         case 'R':
            run_test_root(optarg);
            return 0;

         case 'I':
            run_test_integral(optarg);
            return 0;

         default:
            fprintf(stderr, "Unknown option. Use --help.\n");
            return 1;
      }
   }

   if (optind < argc)
   {
      fprintf(stderr, "Unexpected argument: %s\n", argv[optind]);
      return 1;
   }

#ifdef GENERATED_FUNCTIONS
   if (!calculate_generated(&x12, &x13, &x23, &it12, &it13, &it23, &area))
   {
      return 1;
   }
#else
   x12 = root(func1, func2, 5.0, 6.0, eps1);
   it12 = root_iterations;

   x13 = root(func1, func3, 1.0, 2.0, eps1);
   it13 = root_iterations;

   x23 = root(func2, func3, 4.0, 5.0, eps1);
   it23 = root_iterations;

   area = integral(sub_func13, x13, x23, eps2) +
          integral(sub_func12, x23, x12, eps2);
#endif

   // Printing intersection points if requested
   if (show_roots)
   {
      printf("%.10f %.10f %.10f\n", x12, x13, x23);
   }

   // Printing iteration counts if requested
   if (show_iterations)
   {
      printf("%u %u %u\n", it12, it13, it23);
   }

   if (!show_roots && !show_iterations)
   {
      printf("%.10f\n", area);
   }

   return 0;
}
