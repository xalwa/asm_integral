#include <stdio.h>
#include <getopt.h>
#include <stdlib.h>
#include <math.h>

extern double func1(double x);
extern double func2(double x);
extern double func3(double x);

static double eps1 = 0.000001;
static double eps2 = 0.000001;

static unsigned root_iterations = 0; 

typedef double afunc(double);

double root(afunc *f, afunc *g, double a, double b, double eps); 
// Finding the intersection of functions using the bisection method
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

int main(int argc, char* argv[]) {
   double x12 = root(func1, func2, 5, 6, eps1);
   double x13 = root(func1, func3, 1, 2, eps1);
   double x23 = root(func2, func3, 4, 5, eps1);

   printf("%lf %lf %lf\n", x12, x13, x23);
   
   double area = integral(sub_func13, x13, x23, eps2) +
                 integral(sub_func12, x23, x12, eps2);
   
   printf("%lf\n", area);

   return 0;
}
