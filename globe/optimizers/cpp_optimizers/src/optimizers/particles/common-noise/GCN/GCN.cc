/*
 * Created in 2025 by Gaëtan Serré
 */

#include "optimizers/particles/common-noise/GCN/GCN.hh"
#include "optimizers/particles/particles_utils.hh"
#include <unsupported/Eigen/MatrixFunctions>
#include <Eigen/Dense>

Eigen::MatrixXd GCN::compute_noise(const Eigen::MatrixXd &particles)
{
  int d = particles.cols();
  Eigen::MatrixXd rbf_matrix = rbf(particles, this->sigma);

  // Compute the square root of the RBF matrix
  Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> es(rbf_matrix);

  // Ensure positive semi-definiteness
  auto D = es.eigenvalues().cwiseMax(0);
  Eigen::MatrixXd K_sqrt = es.eigenvectors() * D.cwiseSqrt().asDiagonal() * es.eigenvectors().transpose();

  dyn_vector xi = normal_random_vector(this->base_opt->re, particles.rows() * d, 0, 1);
  Eigen::MatrixXd xi_mat = Eigen::Map<Eigen::MatrixXd>(xi.data(), d, particles.rows()).transpose();
  return K_sqrt * xi_mat;
}

void GCN::update_particles(Eigen::MatrixXd *particles, function<double(dyn_vector x)> f, vector<double> *all_evals, vector<dyn_vector> *samples, const int &time_)
{
  // Copy of the particles before the update, used by the filter of the host
  const Eigen::MatrixXd particles_old = this->base_opt->filter != nullptr ? *particles : Eigen::MatrixXd();

  vector<double> evals((*particles).rows());
  for (int i = 0; i < particles->rows(); i++)
  {
    samples->push_back((*particles).row(i));
  }

  dynamic dyn = this->base_opt->compute_dynamics(*particles, f, &evals, time_);

  // Drift update
  this->base_opt->sched->step(particles, dyn.drift, time_);
  double dt = this->base_opt->sched->get_dt();

  Eigen::MatrixXd noise = Eigen::MatrixXd::Zero(particles->rows(), particles->cols());
  // if (time_ <= this->base_opt->iter / 2)
  {
    noise = this->compute_noise(*particles);
  }

  // Independent noise
  if (this->independent_noise)
  {
    (*particles) += dyn.noise * sqrt(dt);
  }

  // Noise update
  for (int j = 0; j < particles->rows(); j++)
  {
    all_evals->push_back(evals[j]);
    particles->row(j) += sqrt(dt) * this->gamma * pow(this->noise_decay, time_) * noise.row(j);
    particles->row(j) = reflect_vector(particles->row(j), this->bounds);
  }
  // Filter of the host, as in Particles_Optimizer::update_particles
  if (this->base_opt->filter != nullptr)
  {
    Eigen::MatrixXd old_copy = particles_old;
    this->base_opt->filter->step(&old_copy, particles);
  }
}

result_eigen GCN::minimize(function<double(dyn_vector)> f)
{
  vector<double> all_evals;
  vector<dyn_vector> samples;
  Eigen::MatrixXd particles(this->base_opt->n_particles, this->base_opt->bounds.size());
  this->base_opt->initialize_particles(&particles, f);
  for (int i = 0; i < this->base_opt->iter; i++)
  {
    this->update_particles(&particles, f, &all_evals, &samples, i);

    if (this->base_opt->has_stop_criterion && min_vec(all_evals) <= this->base_opt->stop_criterion)
      break;
  }
  int argmin = argmin_vec(all_evals);
  return {samples[argmin], all_evals[argmin]};
}