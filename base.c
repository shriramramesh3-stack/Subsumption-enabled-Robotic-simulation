#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <webots/camera.h>
#include <webots/distance_sensor.h>
#include <webots/motor.h>
#include <webots/robot.h>


//---------------------------
#include <webots/receiver.h>
#define COMMUNICATION_CHANNEL 1
//------------------------------

#define MAX_SENSOR_NUMBER 16
#define RANGE (1024 / 2)
#define BOUND(x, a, b) (((x) < (a)) ? (a) : ((x) > (b)) ? (b) : (x))

static WbDeviceTag sensors[MAX_SENSOR_NUMBER], camera,left_motor, right_motor;

//----------------------
static WbDeviceTag communication;
//----------------------




static double matrix[MAX_SENSOR_NUMBER][2];
static int num_sensors;
static double range;
static int time_step = 0;
static double max_speed = 0.0;
static double speed_unit = 1.0;
static int camera_enabled;
static int width,height,pixels;
int hunger=10000,thirst =100000 ,health=1000, temp=0;

static void initialize() {

  wb_robot_init();
  time_step = wb_robot_get_basic_time_step();
  
  //----------------------
  communication = wb_robot_get_device("receiver");
  wb_receiver_enable(communication,time_step);
  //----------------------
  
  const char khepera_name[] = "ds0";
  char sensors_name[5];
  const double(*temp_matrix)[2];
  camera_enabled = 1;
  range = RANGE;
  const double khepera3_matrix[9][2] = {{-5000, -5000},  {-20000, 40000}, {-30000, 50000}, {-70000, 70000}, {70000, -60000},
                                        {50000, -40000}, {40000, -20000}, {-5000, -5000},  {-10000, -10000}};
  const double khepera3_max_speed = 19.1;
  const double khepera3_speed_unit = 0.00053429;
  num_sensors = 9;
  sprintf(sensors_name, "%s", khepera_name);
  temp_matrix = khepera3_matrix;
  range = 2000;
  max_speed = khepera3_max_speed;
  speed_unit = khepera3_speed_unit;
  int i;
  for (i = 0; i < num_sensors; i++) {
    sensors[i] = wb_robot_get_device(sensors_name);
    wb_distance_sensor_enable(sensors[i], time_step);
    if ((i + 1) >= 10) {
      sensors_name[2] = '1';
      sensors_name[3]++;
      if ((i + 1) == 10) {
        sensors_name[3] = '0';
        sensors_name[4] = '\0';
      }
    } else
      sensors_name[2]++;
      
    int j;
    for (j = 0; j < 2; j++)
      matrix[i][j] = temp_matrix[i][j];
  }

  left_motor = wb_robot_get_device("left wheel motor");
  right_motor = wb_robot_get_device("right wheel motor");
  wb_motor_set_position(left_motor, INFINITY);
  wb_motor_set_position(right_motor, INFINITY);
  wb_motor_set_velocity(left_motor, 0.0);
  wb_motor_set_velocity(right_motor, 0.0);
  if (camera_enabled == 1) {
    camera = wb_robot_get_device("camera");
    wb_camera_enable(camera, time_step);
    width = wb_camera_get_width(camera); // all camera use same 
    height = wb_camera_get_height(camera);
    pixels = width*height;
  }
  }
  
//window is used as part of  cCamera. Declaring here so I don't need to redo computation

static void move(int l,int r){
   wb_motor_set_velocity(left_motor, l);
   wb_motor_set_velocity(right_motor, r);
}

static void cCamera(int *rgb){
  const unsigned char *image = wb_camera_get_image(camera);
    for ( int x=0; x < height; x++)  {
      for ( int y=0; y < width; y++){
        rgb[0] += wb_camera_image_get_red(image, width, y, x);
        rgb[2]+= wb_camera_image_get_blue(image, width, y, x);
        rgb[1] += wb_camera_image_get_green(image, width, y, x);
        }}
      rgb[0]/=pixels; // note this windo has 1 more row of pixels
      rgb[1]/=pixels;
      rgb[2]/=pixels;
      }  


static int meta(){
  thirst --;
  hunger --;
  temp++;
  if (thirst <=0 || hunger <=0 || health <=0 || temp>=20000){
    return true;}
  else {
    return false;}}
//----------------------

//Make sure your robot and resourse are both on the same channel type
static void message(){
  int message_printed = 0; 
  if (wb_receiver_get_queue_length(communication) > 0) {
    const char *buffer = wb_receiver_get_data(communication);
    if (message_printed != 1) {
          message_printed = 1;
           }
    int redCheck =1;
    redCheck = strcmp(buffer,"Red");
    //printf("%d", redCheck);
    if (redCheck == 0){
      health --; //if in rage of communication we lose health
      printf("in range \n");
       }
     wb_receiver_next_packet(communication);            
 }
}
//----------------------

int max =1000;
static void drink(int b){
 if (b >180 && thirst<max){
   move(0,0);
  //printf("drinking \n")
   thirst++;} 
else if (b>100){
  move(5,5);
}}



    /*  Your code under here. Don't touch the above, unless you are happy to fix it yourself! it. */

//static int tempmonitor(){
//if (temp <=0 || temp>=500)
  //temp++;
//}
//else {
  //  printf("too hot\n");
//}
//} 

int main() {
  initialize();
  while (wb_robot_step(time_step) != -1 && meta()==false) {
   int rgb[3]={0,0,0}; //make sure to set rgb to 0, else each loop will add to the last
    cCamera(rgb);
      
  //  move(10,10);
    printf("red = %d, green = %d, blue = %d \n", rgb[0], rgb[1], rgb[2]);
    drink(rgb[2]);
    printf("temp= %d\n", temp);
    message();
    }
     
    
 
  do {
    move(0,0); 
    printf("end of robot \n");
  } while (wb_robot_step(time_step) != -1 && meta()==true);
  
  return 0;
}