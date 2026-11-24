# Eye Scan - Detection Algorithm

## Overview
**Eye-Scan** is an iris recognition system that identifies individuals based on the unique texture patterns of the human iris. The algorithm processes an infrared image of the eye, locates the pupil and iris boundaries, extracts the iris texture, and converts it into a binary representation suitable for biometric comparison.

The processing pipeline consists of three main stages:
1. **Eye Segmentation**: Locates the pupil and outer iris boundaries.
2. **Feature Encoding**: Normalizes the iris region, identifies unreliable areas, and extracts discriminative texture features.
3. **Recognition**: Compares the generated iris template against previously registered templates.

![Processing Pipeline](images/software.png)

## Eye Segmentation
Eye segmentation identifies the region containing the iris and separates it from the pupil and surrounding eye structures.

### Image Preprocessing
The input is a single infrared image captured by the camera. The raw sensor data is converted into a grayscale representation suitable for image processing.

Contrast enhancement is applied to improve the visibility of the pupil and iris boundaries. **Gaussian** smoothing reduces noise and small intensity variations that could interfere with subsequent detection.

### Pupil Localization
The pupil is typically one of the darkest regions in an infrared eye image.

Pupil localization is performed through the following operations:
1. **Thresholding**: Separates dark regions from the surrounding image.
2. **Morphological processing**: Removes small irregularities and fills gaps in the segmented regions.
3. **Contour extraction**: Identifies the boundaries of candidate pupil regions.
4. **Candidate filtering**: Rejects regions with unsuitable area, shape, or aspect ratio.
5. **Ellipse fitting**: Estimates the pupil centre and dimensions from the selected contour.

Candidate circularity is evaluated using:

$$C = \frac{4 \pi A}{P^2}$$

where:
- $A$ is the contour area.
- $P$ is the contour perimeter.

The most suitable candidate is selected based on its area and circularity.

### Iris Localization
The outer iris boundary separates the iris texture from the surrounding sclera. Unlike pupil localization, iris localization relies on analysing intensity changes along circular paths.

The image is first rescaled relative to the detected pupil radius, allowing the search to operate at a consistent spatial scale. Candidate iris boundaries are evaluated by sampling pixel intensities at different radii around possible iris centres. Sampling is concentrated around the horizontal portions of the iris, reducing interference from the upper and lower eyelids.
For each radius, the average intensity is calculated from valid sampling points. **Bilinear interpolation** is used to estimate intensities at fractional pixel coordinates.

The radial intensity profile is then analysed to locate the strongest outward intensity increase:

$$D(r) = I(r + \Delta r) - I(r - \Delta r)$$

where:
- $I(r)$ is the average intensity at radius $r$.
- $\Delta r$ is a small radial offset used to compute the intensity difference.

The radius producing the strongest positive response is selected as the likely iris boundary.

Because the pupil and iris are not necessarily concentric, neighbouring centre positions are also evaluated. The candidate with the strongest boundary response is retained.
Bright reflections are detected separately and excluded from the radial intensity measurements.

## Feature Encoding
Once the pupil and iris boundaries have been located, the iris texture is transformed into a representation suitable for feature extraction.

### Iris Normalization
The iris occupies an annular region between the pupil and outer iris boundary. A **rubber-sheet** normalization model unwraps this region into a rectangular image using angular and radial coordinates.

For each angular position, points are calculated on both the pupil and iris boundaries. Intermediate sampling positions are obtained through linear interpolation:

$$x(\theta,\ r) = (1 - r) x_p(\theta) + r x_i(\theta)$$
$$y(\theta,\ r) = (1 - r) y_p(\theta) + r y_i(\theta)$$

where:
- $r$ is the normalised radial position.
- $\theta$ is the angular position.
- $(x_p(\theta), y_p(\theta))$ represents the pupil boundary at angle $\theta$.
- $(x_i(\theta), y_i(\theta))$ represents the iris boundary at angle $\theta$.

This transformation accommodates differences between the pupil and iris centres.

The image is smoothed before resampling to reduce aliasing. **Bilinear interpolation** is then used to obtain pixel intensities at the calculated sampling positions. The resulting rectangular image provides a consistent representation of iris texture across different captures.

### Image Enhancement
The normalised iris texture undergoes **Gaussian** smoothing along the radial direction. This reduces small intensity fluctuations between neighbouring radial samples while preserving angular texture variations. The smoothing operation prepares the image for frequency-domain feature extraction.

### Reflection and Occlusion Masking
Not every part of the normalised iris contains reliable biometric information. Reflections, eyelids, eyelashes, and image boundaries can introduce regions unsuitable for encoding.

The algorithm constructs a validity mask using two complementary approaches:
1. **Reflection detection**: Morphological top-hat filtering identifies localised bright regions, followed by thresholding and dilation.
2. **Statistical occlusion detection**: Pixel intensities are compared against a robust reference derived from selected iris regions.

Statistical variability is estimated using the median absolute deviation:
$$\text{MAD} = \text{median}(|x_i - \text{median}(x)|)$$

A robust standard deviation estimate can be obtained from the MAD and used to identify unusually large intensity deviations. Detected unreliable regions are excluded from subsequent biometric comparisons through the validity mask.

### Log-Gabor Filtering
A one-dimensional **Log-Gabor** filter is applied along the angular direction of the normalised iris. The image is transformed into the frequency domain using the **Discrete Fourier Transform (DFT)**. Each radial row is processed independently.

The **Log-Gabor** frequency response is defined as:

$$G(f) = \exp \left( - \frac{(\log(f / f_0))^2}{2 (\log(\sigma / f_0))^2} \right)$$

where:
- $f$ is the spatial frequency.
- $f_0$ is the filter's centre frequency.
- $\sigma$ controls the bandwidth of the filter.

The filter emphasises selected spatial frequency components associated with iris texture while suppressing others. The filtered spectrum is transformed back into the spatial domain using the **inverse DFT**.

By retaining one side of the frequency spectrum, the algorithm produces complex-valued responses containing real and imaginary components. These components provide phase information used during binary feature encoding.

### Iris Code Generation
The complex filter responses are spatially sampled to produce a compact binary iris template. Each complex response contributes two binary values determined by the signs of its real and imaginary components:

$$
b_{real} =
\begin{cases}
1, & \text{if  } \Re(z) \ge 0 \\
0, & \text{otherwise}
\end{cases}
$$

$$
b_{imag} =
\begin{cases}
1, & \text{if  } \Im(z) \ge 0 \\
0, & \text{otherwise}
\end{cases}
$$

Responses with very small magnitudes are more sensitive to noise and minor image variations. Such responses are treated as fragile features and excluded from reliable matching through the validity mask.

The final representation consists of:
- **Binary iris code**: Encodes the extracted phase information.
- **Validity mask**: Identifies which bits are considered reliable for comparison.

## Next Steps
For details on testing and validation methods used in this system, see [Testing & Validation](TESTING.md).

For a more in-depth look into the hardware components, see the [Hardware Components](HARDWARE.md).