/*
 * Created in 2025 by Gaëtan Serré
 */

#include "optimizers/particles/PSO.hh"

class SMD_PSO : public Optimizer
{
public:
  SMD_PSO(
      vec_bounds bounds,
      int n_particles,
      int iter,
      double dt,
      double beta,
      double alpha,
      int filter_type,
      int warmup_type,
      int warmup_iter,
      double gamma,
      double lambda_cn,
      double delta,
      int moment) : Optimizer(bounds, "SMD-PSO"),
                    base_opt(bounds, n_particles, iter, dt, beta, alpha, 0, filter_type, warmup_type, warmup_iter)
  {
    // The base optimizer draws all the random numbers, with the seed of this one
    this->set_seed(this->seed);
    this->gamma = gamma;
    this->lambda = lambda_cn;
    this->delta = delta;
    this->moment = moment;
  }

  virtual void set_stop_criterion(double stop_criterion);
  virtual void set_seed(unsigned long long seed);
  virtual result_eigen minimize(function<double(dyn_vector)> f);
  void set_noise_decay(double noise_decay) { this->noise_decay = noise_decay; }

private:
  double noise_decay = 1.0;
  PSO base_opt;
  double gamma;
  double lambda;
  double delta;
  int moment;
  bool independent_noise;
};