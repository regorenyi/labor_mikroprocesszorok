#include "main.h"
#include "i2c.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "OLED.h"
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

// Enumeration for state machine
typedef enum
{
    OLED_STATE_CCE = 0x00,          // Crystal Clear Electronics
    OLED_STATE_FONTS = 0x01,        // Character set review
    OLED_STATE_LINE = 0x02,         // Random Line generator
    OLED_STATE_RECTANGLE = 0x03,    // Rectangle screen saver
    OLED_STATE_CIRCLE = 0x04,       // Pipe - Circle screen saver
    OLED_STATE_ARC = 0x05,          // Arc
    OLED_STATE_POLYLINE = 0x06,      // Polyline
	OLED_STATE_SMILEY = 0x07,       // Vigyorgó fej
	OLED_STATE_ANGRY = 0x08,        // Mérges fej
	OLED_STATE_GHOST = 0x09,        // Szellem
	OLED_STATE_ROBOT = 0x0A,        // Robot
	OLED_STATE_HEART = 0x0B,        // Szív
	OLED_STATE_DANCE = 0x0C,        // Táncoló pálcikaember
	OLED_STATE_UFO = 0x0D,          // UFO
	OLED_STATE_CAT = 0x0E           // Macska
} OLED_Test_state;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
OLED_Test_state test_state = OLED_STATE_CCE;

GPIO_PinState previous_button_state[3] = {0u, 0u, 0u};
GPIO_PinState current_button_state[3] = {0u, 0u, 0u};

uint8_t start_x = 0u;
uint8_t start_r = 1u;
uint16_t start_angle = 0u;

uint8_t animation_frame = 0u;
uint8_t animation_tick = 0u;
int8_t ufo_x = 0;
int8_t ufo_dir = 1;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

// Random Line generator
void OLED_TestLine()
{
    int random_x1 = rand() % 128; // random number between 0 and 127
    int random_x2 = rand() % 128; // random number between 0 and 127

    OLED_DrawLine((uint8_t)random_x1, 0, (uint8_t)random_x2, 63, WHITE);

    return;
}

// Rectangle screen saver
void OLED_TestRectangle()
{
    uint32_t delta;

    for (delta = 0; delta < 5; delta ++)
    {
        OLED_DrawRectangle(1 + (5*delta),1 + (5*delta) ,OLED_WIDTH-1 - (5*delta),OLED_HEIGHT-1 - (5*delta), WHITE);
    }

    return;
}

// Pipe - Circle screen saver
void OLED_TestCircle(uint8_t* x, uint8_t* r)
{
    OLED_DrawCircle(*x, 31, *r, WHITE);
    *r += 1;
    *x += 2;

    if (100 < *x)
    {
        *x = 0;
        *r = 1;
        OLED_Fill(BLACK);
    }

    return;
}

// Arc
void OLED_TestArc(uint16_t* angle)
{
    OLED_Fill(BLACK);
    OLED_DrawArc(63, 31, 5, *angle, 270+(*angle), WHITE);
    OLED_DrawArc(63, 31, 10, *angle, 270+(*angle), WHITE);
    OLED_DrawArc(63, 31, 15, *angle, 270+(*angle), WHITE);
    OLED_DrawArc(63, 31, 20, *angle, 270+(*angle), WHITE);

    *angle += 10;

    return;
}

// Polyline
void OLED_TestPolyline()
{
  OLED_Vertex loc_vertex[] =
  {
      {63,11},
      {43,20},
      {63,51},
      {83,20},
      {63,11}
  };

  OLED_DrawPolyline(loc_vertex,sizeof(loc_vertex)/sizeof(loc_vertex[0]),WHITE);

  return;
}

// Character set review
void OLED_TestFonts()
{
    OLED_SetCursor(2, 0);
    OLED_WriteString("16x26", Font_16x26, WHITE);
    OLED_SetCursor(2, 26);
    OLED_WriteString("11x18", Font_11x18, WHITE);
    OLED_SetCursor(2, 26+18);
    OLED_WriteString("7x10", Font_7x10, WHITE);
    OLED_SetCursor(2, 26+18+10);
    OLED_WriteString("6x8", Font_6x8, WHITE);

    return;
}

// Crystal Clear Electronics
void OLED_TestCCE()
{
    OLED_SetCursor(25, 5);
    OLED_WriteString("Crystal", Font_11x18, WHITE);
    OLED_SetCursor(36, 5+18);
    OLED_WriteString("Clear", Font_11x18, WHITE);
    OLED_SetCursor(3, 5+18+18);
    OLED_WriteString("Electronics", Font_11x18, WHITE);

    return;
}

// ---------------------------------------------------------------
// 1. Vigyorgó fej (Smiley) - animált kacsintással
// ---------------------------------------------------------------
void OLED_TestSmiley(void)
{
    OLED_Fill(BLACK);

    // Fej körvonala
    OLED_DrawCircle(63, 31, 29, WHITE);

    // Szemek - minden 8. frame-ben kacsint
    if ((animation_frame % 8) == 0)
    {
        // Kacsintás: bal szem behunyva (vonás)
        OLED_DrawLine(45, 22, 55, 22, WHITE);
        OLED_DrawLine(45, 23, 55, 23, WHITE);
        // Jobb szem nyitva
        OLED_DrawCircle(78, 23, 3, WHITE);
        OLED_FillCircle(78, 23, 2, WHITE);
    }
    else
    {
        // Mindkét szem nyitva
        OLED_FillCircle(50, 23, 3, WHITE);
        OLED_FillCircle(78, 23, 3, WHITE);
    }

    // Szemöldökök
    OLED_DrawLine(44, 17, 56, 15, WHITE);
    OLED_DrawLine(72, 15, 84, 17, WHITE);

    // Nagy vigyor - félkör ív
    OLED_DrawArc(63, 35, 18, 20, 160, WHITE);
    OLED_DrawArc(63, 35, 17, 20, 160, WHITE);

    // Száj sarkai
    OLED_DrawLine(46, 40, 48, 46, WHITE);
    OLED_DrawLine(80, 40, 78, 46, WHITE);

    // Piros pír az arcokon (pixelek)
    OLED_DrawPixel(35, 38, WHITE);
    OLED_DrawPixel(36, 39, WHITE);
    OLED_DrawPixel(37, 38, WHITE);
    OLED_DrawPixel(91, 38, WHITE);
    OLED_DrawPixel(92, 39, WHITE);
    OLED_DrawPixel(93, 38, WHITE);

    animation_frame++;
}

// ---------------------------------------------------------------
// 2. Mérges fej (Angry) - villogó szemekkel
// ---------------------------------------------------------------
void OLED_TestAngry(void)
{
    OLED_Fill(BLACK);

    // Fej körvonala
    OLED_DrawCircle(63, 31, 29, WHITE);

    // Mérges szemöldökök (befelé dőlnek)
    OLED_DrawLine(38, 14, 55, 22, WHITE);
    OLED_DrawLine(38, 15, 55, 23, WHITE);
    OLED_DrawLine(88, 14, 71, 22, WHITE);
    OLED_DrawLine(88, 15, 71, 23, WHITE);

    // Szemek - villognak
    if ((animation_frame % 6) < 3)
    {
        OLED_FillCircle(48, 30, 4, WHITE);
        OLED_FillCircle(78, 30, 4, WHITE);
    }
    else
    {
        OLED_DrawCircle(48, 30, 4, WHITE);
        OLED_DrawCircle(78, 30, 4, WHITE);
    }

    // Mérges száj (lefelé görbülő ív)
    OLED_DrawArc(63, 55, 18, 200, 340, WHITE);
    OLED_DrawArc(63, 55, 17, 200, 340, WHITE);

    // Dühös erek a homlokon
    OLED_DrawLine(30, 10, 36, 16, WHITE);
    OLED_DrawLine(36, 10, 30, 16, WHITE);
    OLED_DrawLine(96, 10, 90, 16, WHITE);
    OLED_DrawLine(90, 10, 96, 16, WHITE);

    animation_frame++;
}

// ---------------------------------------------------------------
// 3. Szellem (Ghost) - lebegő animációval
// ---------------------------------------------------------------
void OLED_TestGhost(void)
{
    int8_t offset_y = ((animation_frame / 4) % 2) ? -2 : 2;
    int8_t base_y = 20 + offset_y;

    OLED_Fill(BLACK);

    // Szellem teste - félkör alakú fej
    OLED_DrawCircle(63, base_y + 10, 20, WHITE);
    OLED_DrawCircle(63, base_y + 10, 19, WHITE);

    // Test alsó része (téglalap)
    OLED_DrawRectangle(43, base_y + 10, 83, base_y + 40, WHITE);

    // Hullámos aljzat
    for (int i = 0; i < 4; i++)
    {
        int x = 43 + (i * 10);
        OLED_DrawArc(x + 5, base_y + 40, 5, 0, 180, WHITE);
    }

    // Szemek
    OLED_FillCircle(54, base_y + 10, 4, WHITE);
    OLED_FillCircle(72, base_y + 10, 4, WHITE);

    // Száj (ovális)
    OLED_DrawCircle(63, base_y + 22, 4, WHITE);
    OLED_DrawCircle(63, base_y + 22, 3, WHITE);

    // Lebegő vonalak
    if ((animation_frame % 4) < 2)
    {
        OLED_DrawLine(25, base_y + 15, 25, base_y + 25, WHITE);
        OLED_DrawLine(101, base_y + 15, 101, base_y + 25, WHITE);
    }

    animation_frame++;
}

// ---------------------------------------------------------------
// 4. Robot - villogó antennával és szemekkel
// ---------------------------------------------------------------
void OLED_TestRobot(void)
{
    OLED_Fill(BLACK);

    // Fej
    OLED_DrawRectangle(33, 12, 93, 52, WHITE);

    // Antenna
    OLED_DrawLine(63, 12, 63, 4, WHITE);
    if ((animation_frame % 4) < 2)
    {
        OLED_FillCircle(63, 3, 3, WHITE);
    }
    else
    {
        OLED_DrawCircle(63, 3, 3, WHITE);
    }

    // Szemek - négyzet alakúak, felváltva világítanak
    if ((animation_frame % 6) < 3)
    {
        OLED_FillRectangle(43, 22, 53, 32, WHITE);
        OLED_DrawRectangle(73, 22, 83, 32, WHITE);
    }
    else
    {
        OLED_DrawRectangle(43, 22, 53, 32, WHITE);
        OLED_FillRectangle(73, 22, 83, 32, WHITE);
    }

    // Száj - pixel rács
    for (int x = 50; x < 78; x += 4)
    {
        OLED_DrawLine(x, 40, x, 46, WHITE);
    }

    // Fül
    OLED_DrawRectangle(28, 25, 33, 35, WHITE);
    OLED_DrawRectangle(93, 25, 98, 35, WHITE);

    animation_frame++;
}

// ---------------------------------------------------------------
// 5. Szív - dobogó animációval
// ---------------------------------------------------------------
void OLED_TestHeart(void)
{
    int8_t pulse = (animation_frame % 8 < 4) ? 0 : 2;

    OLED_Fill(BLACK);

    // Szív alak - két kör + háromszög
    int cx1 = 50 - pulse;
    int cx2 = 76 + pulse;
    int cy = 24;
    int r = 15 + pulse;

    OLED_FillCircle(cx1, cy, r, WHITE);
    OLED_FillCircle(cx2, cy, r, WHITE);

    // Alsó háromszög
    for (int y = cy; y < 55 + pulse; y++)
    {
        int half_width = (55 + pulse - y) * 28 / (55 + pulse - cy);
        OLED_DrawLine(63 - half_width, y, 63 + half_width, y, WHITE);
    }

    // "Szeretlek" felirat
    if ((animation_frame % 8) < 4)
    {
        OLED_SetCursor(34, 54);
        OLED_WriteString("Szeretlek!", Font_6x8, WHITE);
    }

    animation_frame++;
}

// ---------------------------------------------------------------
// 6. Táncoló pálcikaember
// ---------------------------------------------------------------
void OLED_TestDance(void)
{
    OLED_Fill(BLACK);

    uint8_t phase = (animation_frame / 3) % 4;

    // Fej
    OLED_DrawCircle(63, 14, 7, WHITE);

    // Mosoly
    OLED_DrawArc(63, 14, 4, 30, 150, WHITE);

    // Szemek
    OLED_DrawPixel(60, 12, WHITE);
    OLED_DrawPixel(66, 12, WHITE);

    // Test
    OLED_DrawLine(63, 21, 63, 40, WHITE);

    // Karok - váltakozó
    switch (phase)
    {
    case 0:
        OLED_DrawLine(63, 26, 45, 18, WHITE);
        OLED_DrawLine(63, 26, 81, 34, WHITE);
        break;
    case 1:
        OLED_DrawLine(63, 26, 45, 34, WHITE);
        OLED_DrawLine(63, 26, 81, 18, WHITE);
        break;
    case 2:
        OLED_DrawLine(63, 26, 45, 26, WHITE);
        OLED_DrawLine(63, 26, 81, 26, WHITE);
        break;
    default:
        OLED_DrawLine(63, 26, 50, 18, WHITE);
        OLED_DrawLine(63, 26, 76, 34, WHITE);
        break;
    }

    // Lábak - váltakozó
    switch (phase)
    {
    case 0:
        OLED_DrawLine(63, 40, 50, 55, WHITE);
        OLED_DrawLine(63, 40, 76, 55, WHITE);
        break;
    case 1:
        OLED_DrawLine(63, 40, 76, 55, WHITE);
        OLED_DrawLine(63, 40, 50, 55, WHITE);
        break;
    case 2:
        OLED_DrawLine(63, 40, 55, 55, WHITE);
        OLED_DrawLine(63, 40, 71, 55, WHITE);
        break;
    default:
        OLED_DrawLine(63, 40, 45, 50, WHITE);
        OLED_DrawLine(63, 40, 81, 50, WHITE);
        break;
    }

    // Zenei hangok
    if ((animation_frame % 4) < 2)
    {
        OLED_SetCursor(100, 5);
        OLED_WriteString("~", Font_11x18, WHITE);
        OLED_SetCursor(15, 5);
        OLED_WriteString("~", Font_11x18, WHITE);
    }

    animation_frame++;
}

// ---------------------------------------------------------------
// 7. UFO - repülő csészealj
// ---------------------------------------------------------------
void OLED_TestUFO(void)
{
    OLED_Fill(BLACK);

    // Csillagok a háttérben (statikus)
    OLED_DrawPixel(10, 10, WHITE);
    OLED_DrawPixel(30, 8, WHITE);
    OLED_DrawPixel(95, 12, WHITE);
    OLED_DrawPixel(118, 9, WHITE);
    OLED_DrawPixel(20, 55, WHITE);
    OLED_DrawPixel(110, 58, WHITE);

    // UFO pozíció frissítése
    ufo_x += ufo_dir * 2;
    if (ufo_x > 40 || ufo_x < -40)
    {
        ufo_dir = -ufo_dir;
    }

    int cx = 63 + ufo_x;
    int cy = 28;

    // Csészealj teteje (kupola)
    OLED_DrawArc(cx, cy, 14, 180, 360, WHITE);
    OLED_DrawArc(cx, cy, 13, 180, 360, WHITE);

    // Csészealj teste (ellipszis)
    for (int y = cy; y < cy + 6; y++)
    {
        int w = 26 - (y - cy);
        OLED_DrawLine(cx - w, y, cx + w, y, WHITE);
    }

    // Ablakok a kupolán
    OLED_DrawPixel(cx - 6, cy - 8, WHITE);
    OLED_DrawPixel(cx, cy - 10, WHITE);
    OLED_DrawPixel(cx + 6, cy - 8, WHITE);

    // Fényvető nyaláb - pulzáló
    if ((animation_frame % 4) < 3)
    {
        for (int y = cy + 6; y < cy + 20; y++)
        {
            int w = (y - cy - 6) / 2 + 4;
            OLED_DrawLine(cx - w, y, cx + w, y, WHITE);
        }
    }

    animation_frame++;
}

// ---------------------------------------------------------------
// 8. Macska - farokcsóválással és pislogással
// ---------------------------------------------------------------
void OLED_TestCat(void)
{
    OLED_Fill(BLACK);

    // Test
    OLED_DrawCircle(63, 38, 22, WHITE);
    OLED_DrawCircle(63, 38, 21, WHITE);

    // Fej
    OLED_DrawCircle(63, 22, 15, WHITE);

    // Fülek (háromszögek)
    OLED_DrawLine(50, 12, 46, 0, WHITE);
    OLED_DrawLine(46, 0, 58, 10, WHITE);
    OLED_DrawLine(76, 12, 80, 0, WHITE);
    OLED_DrawLine(80, 0, 68, 10, WHITE);

    // Belső fül
    OLED_DrawLine(51, 11, 48, 3, WHITE);
    OLED_DrawLine(48, 3, 57, 10, WHITE);
    OLED_DrawLine(75, 11, 78, 3, WHITE);
    OLED_DrawLine(78, 3, 69, 10, WHITE);

    // Szemek - pislogás
    if ((animation_frame % 10) < 8)
    {
        OLED_FillCircle(56, 22, 3, WHITE);
        OLED_FillCircle(70, 22, 3, WHITE);
        // Pupillák
        OLED_DrawPixel(56, 22, BLACK);
        OLED_DrawPixel(70, 22, BLACK);
    }
    else
    {
        // Csukott szemek
        OLED_DrawLine(53, 22, 59, 22, WHITE);
        OLED_DrawLine(67, 22, 73, 22, WHITE);
    }

    // Orr
    OLED_DrawPixel(63, 27, WHITE);
    OLED_DrawPixel(63, 28, WHITE);

    // Bajusz
    OLED_DrawLine(50, 27, 40, 25, WHITE);
    OLED_DrawLine(50, 29, 40, 30, WHITE);
    OLED_DrawLine(76, 27, 86, 25, WHITE);
    OLED_DrawLine(76, 29, 86, 30, WHITE);

    // Farok - csóválás
    uint8_t tail_phase = (animation_frame / 3) % 4;
    int tail_dx = 0;
    switch (tail_phase)
    {
    case 0: tail_dx = 0; break;
    case 1: tail_dx = 5; break;
    case 2: tail_dx = 10; break;
    case 3: tail_dx = 5; break;
    }
    OLED_DrawLine(85, 40, 95 + tail_dx, 30 - tail_dx, WHITE);
    OLED_DrawLine(95 + tail_dx, 30 - tail_dx, 105 + tail_dx, 25, WHITE);

    // Mancsok
    OLED_DrawLine(50, 58, 50, 62, WHITE);
    OLED_DrawLine(76, 58, 76, 62, WHITE);

    animation_frame++;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C2_Init();
  /* USER CODE BEGIN 2 */

  OLED_Init();

  HAL_Delay(1000);
  OLED_Fill(BLACK);
  OLED_UpdateScreen();
  HAL_Delay(1000);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	    // Button handling - read the button states
	    current_button_state[0] = HAL_GPIO_ReadPin(HMI_BTN_2_GPIO_Port, HMI_BTN_2_Pin);
	    current_button_state[1] = HAL_GPIO_ReadPin(HMI_BTN_3_GPIO_Port, HMI_BTN_3_Pin);
	    current_button_state[2] = HAL_GPIO_ReadPin(HMI_BTN_4_GPIO_Port, HMI_BTN_4_Pin);

	    // Left button
	    // Left button
	    if ((current_button_state[0] != previous_button_state[0]) && (GPIO_PIN_RESET == current_button_state[0]))
	    {
	        if(OLED_STATE_CCE == test_state)
	        {
	            test_state = OLED_STATE_CAT;   // Az utolsó állapot
	        }
	        else
	        {
	            test_state -= 1;
	        }

	        // Cleanup the screen
	        OLED_Fill(BLACK);
	        OLED_UpdateScreen();
	        animation_frame = 0;   // Animáció visszaállítása
	    }

	    // Right button
	    if ((current_button_state[2] != previous_button_state[2]) && (GPIO_PIN_RESET == current_button_state[2]))
	    {
	        if(OLED_STATE_CAT == test_state)   // Az utolsó állapot
	        {
	            test_state = OLED_STATE_CCE;
	        }
	        else
	        {
	            test_state += 1;
	        }

	        // Cleanup the screen
	        OLED_Fill(BLACK);
	        OLED_UpdateScreen();
	        animation_frame = 0;   // Animáció visszaállítása
	    }

	    // Inverse color button
	    if ((current_button_state[1] != previous_button_state[1]) && (GPIO_PIN_RESET == current_button_state[1]))
	    {
	        if(OFF == OLED_GetDisplayInverse())
	        {
	            // Set inverse color
	            OLED_SetDisplayInverse(ON);
	        }
	        else
	        {
	            // Set normal color
	            OLED_SetDisplayInverse(OFF);
	        }
	    }

	    // Button state can be monitored on LEDs
	    HAL_GPIO_WritePin(HMI_LED_2_GPIO_Port, HMI_LED_2_Pin, current_button_state[0]);
	    HAL_GPIO_WritePin(HMI_LED_3_GPIO_Port, HMI_LED_3_Pin, current_button_state[1]);
	    HAL_GPIO_WritePin(HMI_LED_4_GPIO_Port, HMI_LED_4_Pin, current_button_state[2]);

	    // Save the current button states
	    previous_button_state[0] = current_button_state[0];
	    previous_button_state[1] = current_button_state[1];
	    previous_button_state[2] = current_button_state[2];

	    // Select OLED test function
	    switch (test_state)
	    {
	    case OLED_STATE_FONTS:			// Character set review
	        OLED_TestFonts();
	        break;
	    case OLED_STATE_LINE:			// Random Line generator
	        OLED_TestLine();
	        break;
	    case OLED_STATE_RECTANGLE:		// Rectangle screen saver
	        OLED_TestRectangle();
	        break;
	    case OLED_STATE_CIRCLE:			// Pipe - Circle screen saver
	        OLED_TestCircle(&start_x, &start_r);
	        break;
	    case OLED_STATE_ARC:			// Arc
	        OLED_TestArc(&start_angle);
	        break;
	    case OLED_STATE_POLYLINE:		// Polyline
	        OLED_TestPolyline();
	        break;
	    case OLED_STATE_SMILEY:			// Vigyorgó fej
			OLED_TestSmiley();
			break;
		case OLED_STATE_ANGRY:			// Mérges fej
			OLED_TestAngry();
			break;
		case OLED_STATE_GHOST:			// Szellem
			OLED_TestGhost();
			break;
		case OLED_STATE_ROBOT:			// Robot
			OLED_TestRobot();
			break;
		case OLED_STATE_HEART:			// Szív
			OLED_TestHeart();
			break;
		case OLED_STATE_DANCE:			// Táncoló pálcikaember
			OLED_TestDance();
			break;
		case OLED_STATE_UFO:			// UFO
			OLED_TestUFO();
			break;
		case OLED_STATE_CAT:			// Macska
			OLED_TestCat();
			break;
		case OLED_STATE_CCE:   			 // Crystal Clear Electronics
			default:
			OLED_TestCCE();
			break;
	    }

	    OLED_UpdateScreen();
	    HAL_Delay(50);

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
